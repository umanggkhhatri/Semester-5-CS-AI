import os
import sys
import logging
from collections import defaultdict, deque
from datetime import datetime

import pandas as pd


class ExamSeatingManager:
    """
    Reads timetable, course<->roll mappings and room capacities,
    then produces seating allocations (Best-Fit per room) and two Excel outputs:
      - op_overall_seating_arrangement.xlsx
      - op_seats_left.xlsx

    Parameters:
      buffer_pct: percent of each room to reserve as buffer (e.g. 5)
      density: 'dense' or 'sparse' (sparse roughly halves effective capacity)
    """
    def _init_(self, buffer_pct: float = 5.0, density: str = "dense"):
        self.buffer_pct = float(buffer_pct)
        self.density = density.lower()
        self._setup_logger()

        # Dataframes loaded from input
        self.df_timetable = None
        self.df_course_roll = None
        self.df_roll_name = None
        self.df_room_capacity = None

        # Outputs / intermediate structures
        self.allocations = []       # list of dicts describing allocations
        self.room_usage_totals = {}  # room_no -> allocated_count

    def _setup_logger(self):
        handlers = [
            logging.StreamHandler(sys.stdout),
            logging.FileHandler("errors.txt", mode="a")
        ]
        logging.basicConfig(
            level=logging.INFO,
            format="%(asctime)s - %(levelname)s - %(message)s",
            handlers=handlers
        )
        self.logger = logging.getLogger(_name_)

    # ---------- IO ----------
    def load_inputs(self, path="input_data_tt.xlsx"):
        """Load required worksheets from the single Excel workbook."""
        try:
            self.df_timetable = pd.read_excel(path, sheet_name="in_timetable")
            self.logger.info("Loaded timetable sheet")
            self.df_course_roll = pd.read_excel(path, sheet_name="in_course_roll_mapping")
            self.logger.info("Loaded course-roll mapping")
            self.df_roll_name = pd.read_excel(path, sheet_name="in_roll_name_mapping")
            self.logger.info("Loaded roll-name mapping")
            self.df_room_capacity = pd.read_excel(path, sheet_name="in_room_capacity")
            self.logger.info("Loaded room capacity sheet")
        except FileNotFoundError:
            self.logger.error(f"Input workbook '{path}' not found.")
            raise
        except Exception as exc:
            self.logger.error(f"Failed to load inputs: {exc}")
            raise

    # ---------- Preprocessing ----------
    def sanitize(self):
        """Basic cleaning: trim whitespace, drop empty rows and normalize date format."""
        try:
            if self.df_timetable is not None:
                self.df_timetable = self.df_timetable.dropna(how="all").copy()
                if "Date" in self.df_timetable.columns:
                    try:
                        # Store dates consistently as strings like mm/dd/YYYY
                        self.df_timetable["Date"] = pd.to_datetime(
                            self.df_timetable["Date"], errors="coerce"
                        ).dt.strftime("%m/%d/%Y")
                    except Exception as e:
                        self.logger.warning(f"Could not normalize timetable Date column: {e}")

            if self.df_course_roll is not None:
                self.df_course_roll = self.df_course_roll.dropna(how="all").copy()
                if "course_code" in self.df_course_roll.columns:
                    self.df_course_roll["course_code"] = self.df_course_roll["course_code"].astype(str).str.strip()
                if "rollno" in self.df_course_roll.columns:
                    self.df_course_roll["rollno"] = self.df_course_roll["rollno"].astype(str).str.strip()

            if self.df_roll_name is not None:
                self.df_roll_name = self.df_roll_name.dropna(how="all").copy()
                if "Roll" in self.df_roll_name.columns:
                    self.df_roll_name["Roll"] = self.df_roll_name["Roll"].astype(str).str.strip()
                if "Name" in self.df_roll_name.columns:
                    self.df_roll_name["Name"] = self.df_roll_name["Name"].astype(str).str.strip()

            if self.df_room_capacity is not None:
                self.df_room_capacity = self.df_room_capacity.dropna(subset=["Room No.", "Exam Capacity", "Block"]).copy()
                self.df_room_capacity["Room No."] = self.df_room_capacity["Room No."].astype(str).str.strip()
                self.df_room_capacity["Block"] = self.df_room_capacity["Block"].astype(str).str.strip()

            self.logger.info("Preprocessing finished")
        except Exception as exc:
            self.logger.error(f"Error during preprocessing: {exc}")
            raise

    # ---------- Helpers ----------
    def students_for_course(self, course_code: str):
        """Return list of roll numbers for a course (empty list if missing)."""
        if self.df_course_roll is None:
            return []
        df = self.df_course_roll[self.df_course_roll["course_code"] == course_code]
        if df.empty:
            return []
        return df["rollno"].astype(str).tolist()

    def effective_capacity(self, raw_capacity: int) -> int:
        """Compute effective capacity after buffer and density mode adjustments."""
        if raw_capacity is None:
            return 0
        try:
            base = raw_capacity * (1.0 - self.buffer_pct / 100.0)
            if self.density == "sparse":
                return int(base // 2)
            return int(base)
        except Exception:
            return int(raw_capacity)

    def _sort_rooms_in_df(self, rooms_df: pd.DataFrame) -> pd.DataFrame:
        """Return rooms df sorted by block/room in a stable manner."""
        def sort_key(room_no: str):
            # attempt to split B-<number> style; fallback to numeric
            try:
                if "-" in room_no:
                    part_a, part_b = room_no.split("-", 1)
                    return (part_a, int(part_b) if part_b.isdigit() else part_b)
                return ("B1", int(room_no) if room_no.isdigit() else room_no)
            except Exception:
                return ("", room_no)
        rooms_df = rooms_df.copy()
        rooms_df["_sort_key"] = rooms_df["Room No."].apply(sort_key)
        rooms_df = rooms_df.sort_values("_sort_key").drop(columns="_sort_key")
        return rooms_df

    def detect_roll_clashes(self, course_list, slot_label, date_str) -> bool:
        """
        Returns True if there are no clashes; False if any student appears in >1 course in the list.
        Logs warnings for clashes.
        """
        try:
            mapping = defaultdict(list)
            for c in course_list:
                for r in self.students_for_course(c):
                    mapping[r].append(c)

            clash_found = False
            for roll, courses in mapping.items():
                if len(courses) > 1:
                    clash_found = True
                    self.logger.warning(f"Student {roll} scheduled in multiple courses {courses} in {slot_label} on {date_str}")

            if clash_found:
                self.logger.warning(f"Roll clash(s) found for {slot_label} on {date_str}")
            return not clash_found
        except Exception as exc:
            self.logger.error(f"Error checking roll clashes: {exc}")
            # if an error occurs, return True so allocation proceeds but with caution
            return True

    # ---------- Allocation ----------
    def _initialize_room_state(self):
        """Return a dict of room_no -> (effective_capacity, used_so_far)."""
        room_state = {}
        if self.df_room_capacity is None:
            return room_state
        rooms_df = self._sort_rooms_in_df(self.df_room_capacity)
        for _, r in rooms_df.iterrows():
            room_no = str(r["Room No."])
            raw_cap = r.get("Exam Capacity", 0)
            eff = self.effective_capacity(raw_cap)
            room_state[room_no] = (eff, 0)
        return room_state

    def best_fit_allocate(self, course_code: str, student_rolls: list, room_state: dict):
        """
        Try to allocate all students of a course into available rooms using a best-fit-like strategy:
          - choose rooms with smallest remaining capacity that still fit students
        Raises ValueError if allocation cannot be completed.
        Returns: list of allocations: {'room': room_no, 'students': [...], 'count': n}
        """
        if not student_rolls:
            return []

        remaining_queue = deque(student_rolls)
        allocations = []

        # Sort rooms by current remaining capacity (ascending) to achieve best-fit
        room_list = sorted([(r, cap, used) for r, (cap, used) in room_state.items()],
                           key=lambda t: (t[1] - t[2]))

        for room_no, cap, used in room_list:
            if not remaining_queue:
                break
            remaining_capacity = cap - used
            if remaining_capacity <= 0:
                continue

            n_to_place = min(len(remaining_queue), remaining_capacity)
            placed = [remaining_queue.popleft() for _ in range(n_to_place)]
            allocations.append({"room": room_no, "students": placed, "count": len(placed)})

            # update room_state
            room_state[room_no] = (cap, used + len(placed))

        if remaining_queue:
            # cannot fit all students
            raise ValueError(f"Not enough seats to place all students for course {course_code}")

        return allocations

    # ---------- Slot / day processing ----------
    def _process_slot_row(self, date_str, day_name, slot_name, courses_cell):
        """Process a single timetable cell containing semi-colon separated course codes."""
        if pd.isna(courses_cell) or str(courses_cell).strip().upper() == "NO EXAM":
            self.logger.info(f"No exam in {slot_name} on {date_str}")
            return

        # parse course list
        courses = [c.strip() for c in str(courses_cell).split(";") if c.strip()]
        self.logger.info(f"{slot_name} on {date_str}: found {len(courses)} course(s)")

        # check for roll clashes (logs warnings if any)
        self.detect_roll_clashes(courses, slot_name, date_str)

        # collect sizes and students, sort by size descending
        course_info = []
        for c in courses:
            studs = self.students_for_course(c)
            course_info.append((c, len(studs), studs))
        course_info.sort(key=lambda t: t[1], reverse=True)

        # create room state for the slot
        room_state = self._initialize_room_state()

        # allocate each course (largest first)
        for course_code, size, students in course_info:
            try:
                allocs = self.best_fit_allocate(course_code, students, room_state)
                for a in allocs:
                    self.allocations.append({
                        "Date": date_str,
                        "Day": day_name,
                        "course_code": course_code,
                        "Room": a["room"],
                        "Allocated_students_count": a["count"],
                        "Roll_list": ";".join(a["students"])
                    })

                    # track totals for seats-left summary
                    self.room_usage_totals[a["room"]] = self.room_usage_totals.get(a["room"], 0) + a["count"]

                self.logger.info(f"Allocated course {course_code} ({size} students)")
            except ValueError as exc:
                self.logger.error(f"Allocation failed for course {course_code}: {exc}")

    def create_day_slot_folders(self):
        """Create folder structure like 'MM-DD-YYYY_<Day>/morning' and '.../evening'."""
        if self.df_timetable is None:
            self.logger.warning("No timetable loaded; skipping folder creation")
            return

        for _, row in self.df_timetable.iterrows():
            date_cell = row.get("Date", "")
            day_cell = row.get("Day", "")
            if pd.isna(date_cell) or pd.isna(day_cell):
                continue
            try:
                folder_name = str(date_cell).replace("/", "-") + "_" + str(day_cell)
                morning_path = os.path.join(folder_name, "morning")
                evening_path = os.path.join(folder_name, "evening")
                os.makedirs(morning_path, exist_ok=True)
                os.makedirs(evening_path, exist_ok=True)
            except Exception as exc:
                self.logger.warning(f"Could not create folder for {date_cell}: {exc}")

        self.logger.info("Folder structure creation complete")

    # ---------- Outputs ----------
    def write_outputs(self):
        """Write overall seating and seats-left Excel files."""
        try:
            # overall seating
            out_df = pd.DataFrame(self.allocations)
            if not out_df.empty:
                cols = ["Date", "Day", "course_code", "Room", "Allocated_students_count", "Roll_list"]
                # ensure columns exist even if empty
                for c in cols:
                    if c not in out_df.columns:
                        out_df[c] = ""
                out_df = out_df[cols]
                out_df.to_excel("op_overall_seating_arrangement.xlsx", index=False)
                self.logger.info("Wrote op_overall_seating_arrangement.xlsx")
            else:
                self.logger.warning("No seating allocations to write")

            # seats left summary
            if self.df_room_capacity is not None:
                rows = []
                for _, r in self.df_room_capacity.iterrows():
                    room_no = str(r["Room No."])
                    raw_cap = r.get("Exam Capacity", 0)
                    block = r.get("Block", "")
                    allocated = self.room_usage_totals.get(room_no, 0)
                    vacant = raw_cap - allocated
                    rows.append({
                        "Room No.": room_no,
                        "Exam Capacity": raw_cap,
                        "Block": block,
                        "Alloted": allocated,
                        "Vacant (B-C)": vacant
                    })
                seats_left_df = pd.DataFrame(rows)
                if not seats_left_df.empty:
                    seats_left_df.to_excel("op_seats_left.xlsx", index=False)
                    self.logger.info("Wrote op_seats_left.xlsx")
                else:
                    self.logger.warning("No room capacity rows to write")
            else:
                self.logger.warning("Room capacity not loaded; skipping seats-left output")

        except Exception as exc:
            self.logger.error(f"Failed to write outputs: {exc}")
            raise

    # ---------- Run ----------
    def run(self):
        """Complete end-to-end execution."""
        self.logger.info("Starting ExamSeatingManager run")
        try:
            self.load_inputs()
            self.sanitize()
            self.create_day_slot_folders()

            if self.df_timetable is None:
                self.logger.warning("No timetable to process")
            else:
                for _, row in self.df_timetable.iterrows():
                    date_str = row.get("Date", "")
                    day_name = row.get("Day", "")

                    # morning / evening cells may be absent; use get to avoid KeyError
                    morning_cell = row.get("Morning", None)
                    evening_cell = row.get("Evening", None)

                    self._process_slot_row(date_str, day_name, "Morning", morning_cell)
                    self._process_slot_row(date_str, day_name, "Evening", evening_cell)

            self.write_outputs()
            self.logger.info("Run finished successfully")

        except FileNotFoundError:
            self.logger.error("Run aborted: missing input workbook")
        except Exception as exc:
            self.logger.error(f"Unhandled exception during run: {exc}")
            raise


def main():
    # parameters can be tuned here
    manager = ExamSeatingManager(buffer_pct=5, density="dense")
    manager.run()


if _name_ == "_main_":
    main()