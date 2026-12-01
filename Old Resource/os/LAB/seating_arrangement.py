#!/usr/bin/env python3
"""
Seating Arrangement Orchestrator
Author: (generated)
Based on the assignment description in the uploaded PDF. See assignment for details.
"""

import argparse
import logging
import os
import sys
from collections import defaultdict, Counter
from datetime import datetime
from pathlib import Path

import pandas as pd

# ---------- Logging setup ----------
def setup_logging(out_dir):
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    log_file = out_dir / "seating_arrangement.log"
    err_file = out_dir / "errors.txt"

    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s [%(levelname)s] %(message)s",
        handlers=[
            logging.FileHandler(log_file, encoding="utf-8"),
            logging.StreamHandler(sys.stdout),
        ],
    )

    # extra file for errors only
    error_logger = logging.getLogger("error_logger")
    efh = logging.FileHandler(err_file, encoding="utf-8")
    efh.setLevel(logging.ERROR)
    error_logger.addHandler(efh)
    return logging.getLogger(), error_logger


# ---------- Utilities ----------
def semisplit(s):
    """Split a semicolon-separated list, strip spaces, ignore empties."""
    if pd.isna(s):
        return []
    return [x.strip() for x in str(s).split(";") if x.strip()]


def ensure_list(x):
    if x is None:
        return []
    if isinstance(x, list):
        return x
    return [x]


def make_folder_structure(base_out, date_obj, slot_name):
    # base_out/YYYY-MM-DD/{Morning,Evening}
    date_str = date_obj.strftime("%Y-%m-%d")
    folder = Path(base_out) / date_str / slot_name
    folder.mkdir(parents=True, exist_ok=True)
    return folder


# ---------- Loading Input ----------
def load_inputs(input_xlsx):
    xls = pd.ExcelFile(input_xlsx)
    # Required sheets
    tt = xls.parse("in_timetable")
    course_map = xls.parse("in_course_roll_mapping")
    roll_name = xls.parse("in_roll_name_mapping")
    room_capacity = xls.parse("in_room_capacity")

    # Normalise column names
    tt.columns = [c.strip() for c in tt.columns]
    course_map.columns = [c.strip() for c in course_map.columns]
    roll_name.columns = [c.strip() for c in roll_name.columns]
    room_capacity.columns = [c.strip() for c in room_capacity.columns]

    return tt, course_map, roll_name, room_capacity


# ---------- Prepare data structures ----------
def build_course_rolls(course_map_df):
    """
    Expect course_map_df to contain a 'rollno' and 'course_code' columns.
    Result: dict course_code -> list of rollnos
    """
    df = course_map_df.copy()
    df['rollno'] = df['rollno'].astype(str).str.strip()
    df['course_code'] = df['course_code'].astype(str).str.strip()
    course_rolls = defaultdict(list)
    for _, r in df.iterrows():
        course_rolls[r['course_code']].append(r['rollno'])
    return {k: v for k, v in course_rolls.items()}


def build_roll_name_map(roll_name_df):
    """
    Expect roll_name_df to have 'Roll' and 'Name' columns (or similar).
    Return dict roll -> name; Unknown Name if missing.
    """
    cols = [c for c in roll_name_df.columns]
    # try common names
    if "Roll" in cols and "Name" in cols:
        df = roll_name_df[['Roll', 'Name']].copy()
        df['Roll'] = df['Roll'].astype(str).str.strip()
        df['Name'] = df['Name'].astype(str).str.strip()
        return dict(zip(df['Roll'], df['Name']))
    else:
        # fallback: try first two columns
        a, b = cols[0], cols[1]
        df = roll_name_df[[a, b]].copy()
        df[a] = df[a].astype(str).str.strip()
        df[b] = df[b].astype(str).str.strip()
        return dict(zip(df[a], df[b]))


def build_rooms(room_df, buffer_percent, mode):
    """
    room_df expected columns: 'Room No.', 'Exam Capacity', 'Block'
    buffer_percent: integer (e.g., 5 means 5 seats buffer)
    mode: 'dense' or 'sparse'
    Returns a list of room dicts: {room_no, block, capacity_effective, max_subjects_in_room, per_subject_capacity}
    """
    rooms = []
    for _, r in room_df.iterrows():
        try:
            room_no = str(r.get("Room No.") or r.get("Room No") or "").strip()
            cap_raw = r.get("Exam Capacity")
            block = str(r.get("Block") or "").strip()
            if room_no == "" or pd.isna(cap_raw):
                continue
            try:
                cap_raw = int(float(cap_raw))
            except Exception:
                cap_raw = int(cap_raw)
            effective = cap_raw - buffer_percent
            if effective < 0:
                effective = 0
            if mode == "dense":
                # at most 1 subject per room in dense (as per assignment expectations)
                max_subjects = 1
                per_subject_cap = effective
            else:
                # sparse: at most 2 subjects each up to half effective
                max_subjects = 2
                per_subject_cap = effective // 2
            rooms.append({
                "room_no": room_no,
                "block": block,
                "raw_capacity": cap_raw,
                "effective_capacity": effective,
                "max_subjects": max_subjects,
                "per_subject_capacity": per_subject_cap,
                "allocated_subjects": [],  # list of dicts {course, seats, rolls}
            })
        except Exception as e:
            logging.exception("Error parsing room row: %s", r)
    # sort rooms by effective_capacity ascending for Best-Fit (we will choose smallest room that fits)
    rooms.sort(key=lambda x: x['effective_capacity'])
    return rooms


# ---------- Clash detection ----------
def detect_clashes(course_rolls_for_slot):
    """
    Input: dict course_code -> list of rollnos for that course in the slot
    Returns list of (roll, [courses...]) where roll appears in >1 courses
    """
    roll_to_courses = defaultdict(set)
    for course, rolls in course_rolls_for_slot.items():
        for r in rolls:
            roll_to_courses[r].add(course)
    clashes = []
    for roll, courses in roll_to_courses.items():
        if len(courses) > 1:
            clashes.append((roll, sorted(courses)))
    return clashes


# ---------- Allocation algorithm (Best-Fit + building preference + clustering) ----------
def allocate_best_fit(courses_with_counts, course_rolls, rooms, prefer_same_building=True):
    """
    courses_with_counts: list of (course_code, count) sorted descending by count
    course_rolls: dict course_code -> list of rollnos
    rooms: list of room dicts (mutable) - we will allocate into rooms.
    Strategy:
        - For each course (largest first), attempt to allocate seats by finding best-fit rooms in one building first.
        - For dense: find smallest room with per_subject_capacity >= remaining_students (per_subject_capacity == effective_capacity).
        - For sparse: each room can take up to per_subject_capacity seats for that subject; can use up to 2 subjects/room.
        - Try to minimize number of rooms used and keep rooms inside one building if possible.
    Returns allocations: list of dicts with keys: date, slot, course, room_no, block, seats_allocated, roll_list
    and rooms (modified).
    """
    allocations = []
    # We'll track room usage by block
    rooms_by_block = defaultdict(list)
    for r in rooms:
        rooms_by_block[r['block']].append(r)

    # Helper to allocate into a specific room for a given course
    def allocate_into_room(room, course, need, course_rolls_list):
        # determine how many seats can be assigned in this room for this course
        # room['per_subject_capacity'] is max for this subject (in sparse) or full effective in dense
        already_subjects = len(room['allocated_subjects'])
        if already_subjects >= room['max_subjects']:
            return 0, []
        available_for_subject = room['per_subject_capacity']
        # But if dense (max_subjects==1) then per_subject_capacity == effective_capacity already
        # allocate min(need, available_for_subject)
        assign = min(need, available_for_subject)
        # pick that many rolls from course_rolls_list (pop front)
        assigned_rolls = []
        for _ in range(assign):
            if not course_rolls_list:
                break
            assigned_rolls.append(course_rolls_list.pop(0))
        # record
        room['allocated_subjects'].append({
            'course': course,
            'seats': len(assigned_rolls),
            'rolls': assigned_rolls
        })
        return len(assigned_rolls), assigned_rolls

    # For each course allocate
    for course, count in courses_with_counts:
        remaining = count
        available_rooms_snapshot = [r for r in rooms if r['per_subject_capacity'] > 0 and len(r['allocated_subjects']) < r['max_subjects']]
        if not available_rooms_snapshot:
            # cannot allocate at all
            allocations.append({
                "course": course,
                "room_no": None,
                "block": None,
                "seats_allocated": 0,
                "rolls": []
            })
            continue

        # Prefer building where course has most quota. Simple heuristic:
        # Try blocks one by one: pick block that can accommodate majority. First try to find a single block with sum capacity >= remaining.
        block_capacities = {}
        for block, block_rooms in rooms_by_block.items():
            cap = sum(r['per_subject_capacity'] * (r['max_subjects'] - len(r['allocated_subjects'])) for r in block_rooms)
            block_capacities[block] = cap

        # Choose block that has largest capacity and try allocate there first
        attempts = []
        if prefer_same_building:
            # sort blocks by capacity desc
            attempts = sorted(block_capacities.keys(), key=lambda b: -block_capacities[b])
        else:
            attempts = list(rooms_by_block.keys())

        course_rolls_list = list(course_rolls.get(course, [])).copy()  # copy of roll list (we will pop)
        allocated_total = 0
        used_rooms = []

        for block in attempts:
            if remaining <= 0:
                break
            block_rooms = [r for r in rooms_by_block[block] if r['per_subject_capacity'] > 0 and len(r['allocated_subjects']) < r['max_subjects']]
            # sort block rooms by per_subject_capacity ascending to do best-fit small-to-large
            block_rooms.sort(key=lambda x: x['per_subject_capacity'])
            for room in block_rooms:
                if remaining <= 0:
                    break
                assigned_count, assigned_rolls = allocate_into_room(room, course, remaining, course_rolls_list)
                if assigned_count > 0:
                    allocated_total += assigned_count
                    remaining -= assigned_count
                    used_rooms.append((room, assigned_count, assigned_rolls))
            # if after trying block we have full allocation, good; otherwise try next block

        # If still remaining, try across all blocks in ascending room size (best fit across campus)
        if remaining > 0:
            other_rooms = [r for r in rooms if r['per_subject_capacity'] > 0 and len(r['allocated_subjects']) < r['max_subjects']]
            other_rooms.sort(key=lambda x: x['per_subject_capacity'])
            for room in other_rooms:
                if remaining <= 0:
                    break
                # skip rooms that were already tried (maybe)
                assigned_count, assigned_rolls = allocate_into_room(room, course, remaining, course_rolls_list)
                if assigned_count > 0:
                    allocated_total += assigned_count
                    remaining -= assigned_count
                    used_rooms.append((room, assigned_count, assigned_rolls))

        # After attempting all rooms, record allocations (including partial)
        if allocated_total == 0:
            logging.warning("Could not allocate any seats for course %s (need %d)", course, count)
        # each used room created an allocation record
        for (room, seats, rolls) in used_rooms:
            allocations.append({
                "course": course,
                "room_no": room['room_no'],
                "block": room['block'],
                "seats_allocated": seats,
                "rolls": rolls
            })

        # If still remaining>0 -> cannot allocate all students for this course
        if remaining > 0:
            # record a "cannot allocate" placeholder
            allocations.append({
                "course": course,
                "room_no": "UNALLOCATED",
                "block": None,
                "seats_allocated": 0,
                "rolls": []
            })
            logging.error("Cannot allocate due to excess students for course %s. %d students left unallocated.", course, remaining)

    return allocations, rooms


# ---------- Excel output helpers ----------
def write_overall_excel(allocations, out_file):
    df_rows = []
    # allocations is list of dicts: course, room_no, block, seats_allocated, rolls
    for a in allocations:
        df_rows.append({
            "course_code": a.get("course"),
            "Room": a.get("room_no"),
            "Block": a.get("block"),
            "Allocated_students_count": a.get("seats_allocated"),
            "Roll_list(semicolon_separated)": ";".join(a.get("rolls") or [])
        })
    df = pd.DataFrame(df_rows)
    df.to_excel(out_file, index=False)


def write_seats_left_excel(rooms, out_file):
    # rooms is list of room dicts
    rows = []
    for r in rooms:
        used = sum(s['seats'] for s in r['allocated_subjects'])
        left = r['effective_capacity'] - used
        rows.append({
            "Room No.": r['room_no'],
            "Block": r['block'],
            "Effective Capacity": r['effective_capacity'],
            "Used Seats": used,
            "Seats Left": left,
            "Allocated Subjects": ";".join([f"{s['course']}({s['seats']})" for s in r['allocated_subjects']])
        })
    df = pd.DataFrame(rows)
    df.to_excel(out_file, index=False)


# ---------- Main processing ----------
def process(input_xlsx, buffer, mode, output_dir):
    logger, error_logger = setup_logging(output_dir)
    logger.info("Loading inputs from %s", input_xlsx)
    tt, course_map_df, roll_name_df, room_capacity_df = load_inputs(input_xlsx)

    # Build maps
    course_rolls_map = build_course_rolls(course_map_df)
    roll_name_map = build_roll_name_map(roll_name_df)

    # Build base rooms (we will copy per slot so each slot starts fresh)
    base_rooms = build_rooms(room_capacity_df, buffer, mode)
    logger.info("Loaded %d rooms", len(base_rooms))

    # For each row (date) and for each slot (Morning/Evening) process
    outputs_all = []  # collect overall allocations for all date/slot
    seats_left_all = []  # per slot snapshot

    for _, row in tt.iterrows():
        date_val = row.get("Date")
        if pd.isna(date_val):
            continue
        # ensure date is a datetime
        if not isinstance(date_val, (pd.Timestamp, datetime)):
            try:
                date_val = pd.to_datetime(str(date_val))
            except:
                logger.warning("Skipping bad date row: %s", row)
                continue

        for slot_col, slot_name in [("Morning", "Morning"), ("Evening", "Evening")]:
            slot_str = row.get(slot_col)
            if pd.isna(slot_str) or str(slot_str).strip().upper() == "NO EXAM":
                continue
            # parse semicolon separated course codes
            course_codes = semisplit(slot_str)
            # remove empties
            course_codes = [c for c in course_codes if c]

            # build course counts for this slot
            course_counts = []
            course_rolls_for_slot = {}
            for c in course_codes:
                rolls = course_rolls_map.get(c, [])
                course_counts.append((c, len(rolls)))
                course_rolls_for_slot[c] = list(rolls)

            # detect clashes
            clashes = detect_clashes(course_rolls_for_slot)
            if clashes:
                logger.error("Clashes detected on %s %s slot: %s", date_val.strftime("%Y-%m-%d"), slot_name, clashes)
                error_logger.error("Clashes on %s %s: %s", date_val.strftime("%Y-%m-%d"), slot_name, clashes)

            # allocate: sort courses by descending size
            course_counts.sort(key=lambda x: -x[1])
            # fresh copy of rooms for this slot
            rooms = [dict(r) for r in base_rooms]
            # ensure allocated_subjects list is fresh
            for r in rooms:
                r['allocated_subjects'] = []

            allocations, rooms_after = allocate_best_fit(course_counts, course_rolls_for_slot, rooms, prefer_same_building=True)

            # post-process: create output rows with date & slot
            date_str = date_val.strftime("%Y-%m-%d")
            for a in allocations:
                outputs_all.append({
                    "Date": date_str,
                    "Day": row.get("Day"),
                    "Slot": slot_name,
                    "course_code": a.get("course"),
                    "Room": a.get("room_no"),
                    "Block": a.get("block"),
                    "Allocated_students_count": a.get("seats_allocated"),
                    "Roll_list(semicolon_separated)": ";".join(a.get("rolls") or [])
                })

            # seats-left snapshot (per slot)
            for r in rooms_after:
                used = sum(s['seats'] for s in r['allocated_subjects'])
                seats_left_all.append({
                    "Date": date_str,
                    "Slot": slot_name,
                    "Room No.": r['room_no'],
                    "Block": r['block'],
                    "Effective Capacity": r['effective_capacity'],
                    "Used Seats": used,
                    "Seats Left": max(0, r['effective_capacity'] - used),
                    "Allocated Subjects": ";".join([f"{s['course']}({s['seats']})" for s in r['allocated_subjects']])
                })

    # Write outputs
    out_overall = Path(output_dir) / "op_overall_seating_arrangement.xlsx"
    out_seats = Path(output_dir) / "op_seats_left.xlsx"
    logger.info("Writing overall seating to %s", out_overall)
    pd.DataFrame(outputs_all).to_excel(out_overall, index=False)
    logger.info("Writing seats-left to %s", out_seats)
    pd.DataFrame(seats_left_all).to_excel(out_seats, index=False)
    logger.info("Done. Logs: %s errors: %s", Path(output_dir) / "seating_arrangement.log", Path(output_dir) / "errors.txt")


# ---------- CLI ----------
def cli():
    parser = argparse.ArgumentParser(description="Seating Arrangement Orchestrator")
    parser.add_argument("--input", "-i", required=True,
                        help="Input excel file (contains sheets: in_timetable, in_course_roll_mapping, in_roll_name_mapping, in_room_capacity)")
    parser.add_argument("--buffer", "-b", type=int, default=5,
                        help="Buffer seats to subtract from each room (integer). Example: 5")
    parser.add_argument("--mode", "-m", choices=["sparse", "dense"], default="sparse",
                        help="Allocation mode: 'sparse' (2 subjects per room, each up to half) or 'dense' (one subject fills full effective capacity)")
    parser.add_argument("--output-dir", "-o", default="outputs",
                        help="Output folder for generated Excel files and logs.")
    args = parser.parse_args()
    try:
        process(args.input, args.buffer, args.mode, args.output_dir)
    except Exception as e:
        # log to console and errors
        logger = logging.getLogger()
        logger.exception("Unhandled error during seating arrangement processing: %s", e)
        with open(Path(args.output_dir) / "errors.txt", "a", encoding="utf-8") as ef:
            ef.write(f"Unhandled exception: {e}\n")
        sys.exit(1)


if __name__ == "__main__":
    cli()
