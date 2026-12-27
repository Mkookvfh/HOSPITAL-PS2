#!/usr/bin/env python3
"""Source-contract regression guards for FIFO, simulation ordering and save migration."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]

def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("Unclosed function: " + signature)

class RegressionContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.patient = (ROOT / "src/patient.c").read_text()
        cls.ui = (ROOT / "src/ui.c").read_text()
        cls.staff = (ROOT / "src/staff.c").read_text()
        cls.queue = (ROOT / "src/patient_queue.c").read_text()
        cls.game = (ROOT / "src/game.c").read_text()
        cls.economy = (ROOT / "src/economy.c").read_text()
        cls.save = (ROOT / "src/save.c").read_text()
        cls.render3d = (ROOT / "src/render3d.c").read_text()
        cls.ui = (ROOT / "src/ui.c").read_text()

    def test_fifo_processes_lowest_ticket_first(self):
        step = function_body(self.patient, "void patient_step(void)")
        self.assertRegex(step, r"game\.pat\[order\[j-1\]\]\.ticket\s*>\s*game\.pat\[i\]\.ticket")
        waiting = function_body(self.queue, "int patient_has_older_waiter")
        self.assertIn("q->ticket>=p->ticket", waiting.replace(" ", ""))
        self.assertIn("game_patient_treating(i)", waiting)

    def test_station_reservation_and_queue_priority_contract(self):
        route = function_body(self.patient, "static int route(")
        self.assertIn("!p->queue&&p->tx==nx&&p->ty==ny", route)
        self.assertIn("reserved?W*H*10+1:0", route)
        self.assertIn("score=W*H*20+1+dist[v]*10", route)
        self.assertIn("occupiedMask[ny][nx]", route)
        self.assertIn("p->tx=p->x;p->ty=p->y;p->queue=1", route)

    def test_simulation_tick_order_and_pause_outage_gates(self):
        step = function_body(self.game, "void game_step(void)")
        ordered = [
            "patient_feedback_tick()", "environment_ghost_tick()", "economy_research_tick()",
            "staff_begin_tick(game.doctor_staff,0)", "staff_begin_tick(game.nurse_staff,1)",
            "environment_dirt_tick()", "environment_janitor_step()", "economy_progression_tick()",
            "economy_payroll_tick()", "patient_arrivals_tick()", "events_tick()", "patient_step()"
        ]
        offsets = [step.index(item) for item in ordered]
        self.assertEqual(offsets, sorted(offsets))
        self.assertIn("if(game.paused)return;", step)
        self.assertIn("if(game.outage>0){balance_telemetry_tick();return;}", step.replace(" ", ""))

    def test_training_menu_prices_match_simulation_costs(self):
        self.assertIn("BALANCE_DOCTOR_TRAINING_COST", self.ui)
        self.assertIn("BALANCE_NURSE_TRAINING_COST", self.ui)
        self.assertIn("nurse?BALANCE_NURSE_TRAINING_COST:BALANCE_DOCTOR_TRAINING_COST", self.staff.replace(" ", ""))

    def test_research_doctor_generates_research_on_completed_diagnosis(self):
        step = function_body(self.patient, "void patient_step(void)")
        self.assertIn("game.doctor_extra[si].specialty==2", step)
        self.assertIn("game.research++", step)


    def test_camera_orbit_is_damped_for_extended_play(self):
        update = function_body(self.render3d, "void camera_update(void)")
        self.assertIn("orbit_input*0.78f", update.replace(" ", ""))
        self.assertIn("desired==0.0f?0.22f:0.14f", update.replace(" ", ""))
        self.assertIn("desired*orbit_velocity<0.0f)response=0.32f", update.replace(" ", ""))
        self.assertIn("angle+=orbit_velocity", update)

    def test_camera_pan_remains_screen_relative_after_rotation(self):
        update = function_body(self.render3d, "void camera_update(void)")
        compact = update.replace(" ", "")
        self.assertIn("pan_x=clampf(pan_x+screen_right*cam_c+screen_down*cam_s", compact)
        self.assertIn("pan_y=clampf(pan_y-screen_right*cam_s+screen_down*cam_c", compact)
        self.assertIn("floatspeed=0.090f/scale", compact)
        self.assertIn("?0.34f:0.20f", compact)
        self.assertIn("pan_response=0.38f", compact)

    def test_camera_pan_and_cursor_input_do_not_conflict(self):
        input_body = function_body(self.ui, "void ui_input(u32 buttons)")
        self.assertIn("if(pan&&!layoutMode)", input_body)
        self.assertIn("camera_pan(sx,sy);return;", input_body)
        self.assertIn("camera_cursor_moved()", self.ui)
        self.assertIn("camera_cursor_turn()", self.ui)


    def test_visual_charm_uses_distinct_staff_silhouettes_and_friendly_ghost(self):
        actor = function_body(self.render3d, "static void actor(")
        self.assertIn("role==1", actor)
        self.assertIn("role==2", actor)
        self.assertIn("role==3", actor)
        self.assertIn("stethoscope", actor)
        self.assertIn("medical cross", actor)
        self.assertIn("Stable hair silhouettes", actor)
        self.assertIn("bob+=!walking&&!celebrate", actor)
        self.assertIn("DISEASE_BOUNCY", actor)
        self.assertIn("DISEASE_MODERATE", actor)
        ghost = self.render3d[self.render3d.index("int gx,gy,life=game_ghost"): ]
        self.assertIn("Rounded friendly jelly ghost", ghost)
        self.assertIn("int wink=(game.tick%47)<3", ghost)
        self.assertIn("GS_SETREG_RGBAQ(165,240,225", ghost)

    def test_balance_telemetry_is_wired_into_live_simulation(self):
        for marker in ["balance_telemetry_arrival()", "balance_telemetry_cure()", "balance_telemetry_escape()"]:
            self.assertIn(marker, self.patient)
        for marker in ["balance_telemetry_payroll_shortfall()", "balance_telemetry_research_complete()", "balance_telemetry_star()"]:
            self.assertIn(marker, self.economy)
        self.assertIn("balance_telemetry_tick()", self.game)
        self.assertIn("peakClinicQueue", (ROOT / "src/balance_telemetry.c").read_text())
        self.assertIn("peakWardQueue", (ROOT / "src/balance_telemetry.c").read_text())

    def test_room_traversal_requires_cardinal_steps(self):
        source = (ROOT / "src/map.c").read_text()
        body = function_body(source, "int can_cross(")
        self.assertIn("dx=nx-x,dy=ny-y", body)
        self.assertIn("dy==1||dy==-1", body)
        self.assertIn("dx==1||dx==-1", body)
        self.assertIn("game.door", body)

    def test_all_legacy_save_versions_are_recognized(self):
        for version in range(1, 17):
            self.assertRegex(self.save, rf"version\s*==\s*{version}\b")
        for version in range(1, 17):
            self.assertIn(f"SaveV{version}", self.save)

    def test_save_binary_layout_guards_remain(self):
        for marker in [
            '_Static_assert(sizeof(SaveV1)==576',
            '_Static_assert(sizeof(SaveV2)==644',
            '_Static_assert(sizeof(SaveFile)==SAVE_SIZE',
            's->version=16'
        ]:
            self.assertIn(marker, self.save)

if __name__ == "__main__":
    unittest.main(verbosity=2)
