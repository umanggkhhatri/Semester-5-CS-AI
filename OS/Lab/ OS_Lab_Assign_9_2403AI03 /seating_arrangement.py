"""
Name: Umang Khatri 
Roll No: 2403AI03

"""

import os
import re
import sys
import argparse
import logging
from typing import Dict, List, Tuple, Optional
import pandas as pd


def setup_logging(error_path: str = "errors.txt", log_path: str = "execution.log"):
    with open(error_path, "w", encoding="utf-8") as file:
        file.write("")

    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s [%(levelname)s] %(message)s",
        handlers=[
            logging.FileHandler(log_path, mode="w", encoding="utf-8"),
            logging.StreamHandler(sys.stdout),
        ],
    )


def log_error(message: str, error_path: str = "errors.txt"):
    """Logs errors to console, execution.log, and appends to errors.txt."""
    logging.error(message)
    with open(error_path, "a", encoding="utf-8") as file:
        file.write(message + "\n")


def sanitize_filename(value: str) -> str:
    """Replaces filesystem-hostile characters (like ':', '/', '\\') for folder creation."""
    return re.sub(r'[\\/*?:"<>|]', "_", str(value)).strip()


def clean_dataframe(frame: pd.DataFrame) -> pd.DataFrame:
    """
    Strips textual fields without converting NaNs to 'nan' strings.
    Converts empty whitespace-only strings back to NA.
    """
    for column in frame.columns:
        if frame[column].dtype == "object":
            frame[column] = frame[column].apply(
                lambda value: value.strip() if isinstance(value, str) else value
            )
            frame[column] = frame[column].replace(r"^\s*$", pd.NA, regex=True)
    return frame


def load_inputs(options: argparse.Namespace) -> Tuple[pd.DataFrame, pd.DataFrame, pd.DataFrame, pd.DataFrame]:
    for path, label in [
        (options.timetable, "Timetable"),
        (options.rolls, "Subject Rolls"),
        (options.rooms, "Room Capacity"),
        (options.mapping, "Roll-Name Mapping"),
    ]:
        if not os.path.exists(path):
            log_error(f"Error: Input file for {label} not found at '{path}'")
            sys.exit(1)

    timetable = clean_dataframe(pd.read_excel(options.timetable))
    rolls = clean_dataframe(pd.read_excel(options.rolls))
    room_data = clean_dataframe(pd.read_excel(options.rooms))
    mapping = clean_dataframe(pd.read_excel(options.mapping))

    required_columns = {
        "Timetable": (timetable, ["Day", "Slot", "Subject Code"]),
        "Subject Rolls": (rolls, ["Subject Code", "Roll Number"]),
        "Room Capacity": (room_data, ["Building", "Room", "Capacity", "Room Order"]),
        "Roll-Name Mapping": (mapping, ["Roll Number", "Name"]),
    }

    for source, (frame, columns) in required_columns.items():
        missing = [column for column in columns if column not in frame.columns]
        if missing:
            log_error(f"Error: Missing required columns {missing} in {source} file.")
            sys.exit(1)

    timetable = timetable.dropna(subset=["Day", "Slot", "Subject Code"])
    rolls = rolls.dropna(subset=["Subject Code", "Roll Number"])
    room_data = room_data.dropna(subset=["Building", "Room", "Capacity", "Room Order"])

    room_data["Capacity"] = pd.to_numeric(room_data["Capacity"], errors="coerce")
    room_data["Room Order"] = pd.to_numeric(room_data["Room Order"], errors="coerce")

    if room_data["Capacity"].isna().any() or room_data["Room Order"].isna().any():
        log_error("Error: Non-numeric or missing values found in Capacity or Room Order columns.")
        sys.exit(1)

    room_data["Capacity"] = room_data["Capacity"].astype(int)
    room_data["Room Order"] = room_data["Room Order"].astype(int)

    return timetable, rolls, room_data, mapping


class RoomState:
    def __init__(self, building: str, room: str, original_capacity: int, effective_capacity: int, room_order: int):
        self.building = building
        self.room = room
        self.original_capacity = original_capacity
        self.effective_capacity = effective_capacity
        self.room_order = room_order
        self.allocations: List[Tuple[str, List[str]]] = []

    @property
    def used_seats(self) -> int:
        return sum(len(rolls) for _, rolls in self.allocations)

    @property
    def remaining_seats(self) -> int:
        return self.effective_capacity - self.used_seats

    @property
    def subjects_assigned(self) -> List[str]:
        return [sub for sub, _ in self.allocations]

    def available_capacity_for_subject(self, mode: str, subject: str) -> int:
        if mode == "dense":
            if len(self.allocations) == 0:
                return self.effective_capacity
            return 0
        else:
            subject_limit = self.effective_capacity // 2
            if subject in self.subjects_assigned:
                return 0
            if len(self.allocations) >= 2:
                return 0
            return min(subject_limit, self.remaining_seats)


def pick_best_room(
    rooms: List[RoomState],
    students_left: int,
    subject: str,
    mode: str
) -> Optional[RoomState]:
    available_rooms = [
        room for room in rooms
        if room.available_capacity_for_subject(mode, subject) > 0
    ]
    if not available_rooms:
        return None

    building_names = sorted(list(set(room.building for room in available_rooms)))
    suitable_buildings = []

    for building in building_names:
        building_rooms = [room for room in available_rooms if room.building == building]
        building_capacity = sum(
            room.available_capacity_for_subject(mode, subject) for room in building_rooms
        )
        if building_capacity >= students_left:
            capacities = sorted(
                [room.available_capacity_for_subject(mode, subject) for room in building_rooms],
                reverse=True
            )
            total_capacity = 0
            room_count = 0
            for capacity in capacities:
                total_capacity += capacity
                room_count += 1
                if total_capacity >= students_left:
                    break
            suitable_buildings.append((building, room_count))

    candidates = available_rooms
    if suitable_buildings:
        suitable_buildings.sort(key=lambda item: (item[1], item[0]))
        best_building = suitable_buildings[0][0]
        candidates = [room for room in available_rooms if room.building == best_building]

    fitting_rooms = [
        room for room in candidates
        if room.available_capacity_for_subject(mode, subject) >= students_left
    ]

    if fitting_rooms:
        fitting_rooms.sort(
            key=lambda room: (room.available_capacity_for_subject(mode, subject), room.room_order)
        )
        return fitting_rooms[0]
    else:
        candidates.sort(
            key=lambda room: (-room.available_capacity_for_subject(mode, subject), room.room_order)
        )
        return candidates[0]


def process_slot(
    day: str,
    slot: str,
    subjects: List[str],
    subject_to_rolls: Dict[str, List[str]],
    room_data: pd.DataFrame,
    names_by_roll: Dict[str, str],
    buffer_size: int,
    mode: str
) -> Tuple[Optional[List[dict]], Optional[List[dict]]]:
    roll_subjects: Dict[str, str] = {}
    clash_detected = False

    for subject in subjects:
        for roll_number in subject_to_rolls.get(subject, []):
            if roll_number in roll_subjects:
                clash_message = (
                    f"Clash: roll {roll_number} appears in "
                    f"{roll_subjects[roll_number]} and {subject}"
                )
                log_error(clash_message)
                clash_detected = True
            else:
                roll_subjects[roll_number] = subject

    if clash_detected:
        logging.warning(f"Skipping allocation for {day} - {slot} due to detected student clashes.")
        return None, None

    subject_sizes = [(subject, len(subject_to_rolls.get(subject, []))) for subject in subjects]
    subject_sizes.sort(key=lambda item: item[1], reverse=True)

    room_states: List[RoomState] = [
        RoomState(
            building=str(room_row["Building"]),
            room=str(room_row["Room"]),
            original_capacity=int(room_row["Capacity"]),
            effective_capacity=int(room_row["Capacity"]) - buffer_size,
            room_order=int(room_row["Room Order"]),
        )
        for _, room_row in room_data.iterrows()
    ]
    room_states.sort(key=lambda room: room.room_order)

    for subject, _ in subject_sizes:
        waiting_rolls = list(subject_to_rolls.get(subject, []))

        while waiting_rolls:
            best_room = pick_best_room(room_states, len(waiting_rolls), subject, mode)

            if best_room is None:
                error_message = "Cannot allocate due to excess students"
                log_error(
                    f"{error_message} - Subject: {subject}, "
                    f"Unallocated Students: {len(waiting_rolls)}"
                )
                break

            room_capacity = best_room.available_capacity_for_subject(mode, subject)
            assigned_count = min(len(waiting_rolls), room_capacity)
            assigned_rolls = waiting_rolls[:assigned_count]
            waiting_rolls = waiting_rolls[assigned_count:]

            best_room.allocations.append((subject, assigned_rolls))

    seating_records = []
    for room in room_states:
        for subject, roll_numbers in room.allocations:
            student_names = [
                names_by_roll.get(roll_number, "Unknown Name")
                if pd.notna(names_by_roll.get(roll_number))
                else "Unknown Name"
                for roll_number in roll_numbers
            ]
            seating_records.append({
                "Day": day,
                "Slot": slot,
                "Building": room.building,
                "Room": room.room,
                "Subject Code": subject,
                "Roll Numbers": "; ".join(roll_numbers),
                "Names": "; ".join(student_names),
                "Students Allocated": len(roll_numbers),
            })

    seats_left_records = []
    for room in room_states:
        assigned_subjects = ", ".join(room.subjects_assigned) if room.subjects_assigned else "None"
        seats_left_records.append({
            "Day": day,
            "Slot": slot,
            "Building": room.building,
            "Room": room.room,
            "Original Capacity": room.original_capacity,
            "Effective Capacity": room.effective_capacity,
            "Mode": mode,
            "Used Seats": room.used_seats,
            "Seats Left": room.remaining_seats,
            "Subjects": assigned_subjects,
        })

    return seating_records, seats_left_records


def run_orchestration(options: argparse.Namespace):
    setup_logging()
    logging.info(f"Starting Best-Fit Seating Arrangement Orchestrator in [{options.mode}] mode...")

    if options.buffer < 0:
        log_error(f"Error: Buffer must be a non-negative integer. Received: {options.buffer}")
        sys.exit(1)

    timetable, rolls, room_data, mapping = load_inputs(options)

    for _, room_row in room_data.iterrows():
        effective_capacity = int(room_row["Capacity"]) - options.buffer
        if effective_capacity <= 0:
            log_error(
                f"Error: Room '{room_row['Room']}' in '{room_row['Building']}' has capacity "
                f"{room_row['Capacity']}. With buffer {options.buffer}, effective capacity is "
                f"{effective_capacity} (must be > 0)."
            )
            sys.exit(1)

    valid_mapping = mapping.dropna(subset=["Roll Number"])
    names_by_roll = {}
    for _, mapping_row in valid_mapping.iterrows():
        roll_number = str(mapping_row["Roll Number"])
        student_name = mapping_row["Name"]
        if pd.isna(student_name) or str(student_name).strip() == "":
            names_by_roll[roll_number] = "Unknown Name"
        else:
            names_by_roll[roll_number] = str(student_name).strip()

    subject_to_rolls: Dict[str, List[str]] = {}
    for subject, subject_rows in rolls.groupby("Subject Code"):
        roll_numbers = [
            str(roll_number).strip()
            for roll_number in subject_rows["Roll Number"]
            if pd.notna(roll_number) and str(roll_number).strip() != ""
        ]
        seen_rolls = set()
        unique_rolls = []
        for roll_number in roll_numbers:
            if roll_number not in seen_rolls:
                seen_rolls.add(roll_number)
                unique_rolls.append(roll_number)
        subject_to_rolls[str(subject).strip()] = unique_rolls

    slots = timetable[["Day", "Slot"]].drop_duplicates()

    all_seating = []
    all_seats_left = []

    output_dir = os.path.join(options.output, options.mode)
    os.makedirs(output_dir, exist_ok=True)

    for _, slot_row in slots.iterrows():
        day = str(slot_row["Day"]).strip()
        slot = str(slot_row["Slot"]).strip()
        logging.info(f"Processing Day: {day}, Slot: {slot}")

        subjects = (
            timetable[(timetable["Day"] == day) & (timetable["Slot"] == slot)]["Subject Code"]
            .dropna()
            .astype(str)
            .str.strip()
            .unique()
            .tolist()
        )

        seating_records, seats_left_records = process_slot(
            day=day,
            slot=slot,
            subjects=subjects,
            subject_to_rolls=subject_to_rolls,
            room_data=room_data,
            names_by_roll=names_by_roll,
            buffer_size=options.buffer,
            mode=options.mode,
        )

        if seating_records is not None and seats_left_records is not None:
            safe_day = sanitize_filename(day)
            safe_slot = sanitize_filename(slot)
            slot_dir = os.path.join(output_dir, safe_day, safe_slot)
            os.makedirs(slot_dir, exist_ok=True)

            pd.DataFrame(seating_records).to_excel(
                os.path.join(slot_dir, "overall_seating_arrangement.xlsx"), index=False
            )
            pd.DataFrame(seats_left_records).to_excel(
                os.path.join(slot_dir, "seats_left.xlsx"), index=False
            )

            all_seating.extend(seating_records)
            all_seats_left.extend(seats_left_records)

    seating_cols = [
        "Day", "Slot", "Building", "Room", "Subject Code",
        "Roll Numbers", "Names", "Students Allocated"
    ]
    seats_left_cols = [
        "Day", "Slot", "Building", "Room", "Original Capacity",
        "Effective Capacity", "Mode", "Used Seats", "Seats Left", "Subjects"
    ]

    all_seating_frame = pd.DataFrame(all_seating).reindex(columns=seating_cols)
    all_seats_left_frame = pd.DataFrame(all_seats_left).reindex(columns=seats_left_cols)

    all_seating_frame.to_excel(
        os.path.join(output_dir, "overall_seating_arrangement.xlsx"), index=False
    )
    all_seats_left_frame.to_excel(
        os.path.join(output_dir, "seats_left.xlsx"), index=False
    )

    logging.info(f"Seating arrangement completed for mode: {options.mode}")


def main():
    parser = argparse.ArgumentParser(description="Best-Fit Seating Arrangement Orchestrator")
    parser.add_argument("--timetable", required=True, help="Path to in_timetable.xlsx")
    parser.add_argument("--rolls", required=True, help="Path to in_subject_rolls.xlsx")
    parser.add_argument("--rooms", required=True, help="Path to in_room_capacity.xlsx")
    parser.add_argument("--mapping", required=True, help="Path to in_roll_name_mapping.xlsx")
    parser.add_argument("--buffer", type=int, required=True, help="Room seat buffer")
    parser.add_argument("--mode", choices=["dense", "sparse"], required=True, help="dense or sparse")
    parser.add_argument("--output", default="output", help="Output directory path")

    options = parser.parse_args()

    try:
        run_orchestration(options)
    except Exception as error:
        log_error(f"Fatal Unexpected Error: {error}")
        sys.exit(1)


if __name__ == "__main__":
    main()