"""The tables of scripts from which the boss with the rider, the pouncing, falling, catching and hovering ones and the one
with circling parts pick their moves and attacks. Their entries lie in bank C2, whichever bank the table is in."""

SCRIPT_BANK = 0xC20000

SCRIPT_TABLES = (
    'rider_moves', 'rider_attacks_a', 'rider_attacks_b', 'rider_attacks_c', 'rider_attacks_d',
    'pouncer_moves', 'pouncer_attacks', 'pouncer_first_attacks', 'pouncer_hit_scripts',
    'faller_near_moves', 'faller_far_moves', 'faller_usual_attacks', 'faller_seldom_attacks', 'faller_second_attacks',
    'faller_form2_usual_attacks', 'faller_form2_seldom_attacks', 'faller_form2_second_attacks',
    'catcher_near_moves', 'catcher_middle_moves', 'catcher_far_moves', 'catcher_catch_scripts', 'catcher_hurt_scripts',
    'orbit_attacks_first', 'orbit_attacks_second', 'orbit_attacks_third', 'orbit_special_attacks', 'orbit_near_attacks',
    'hover_near_moves', 'hover_attacks_first', 'hover_attacks_second', 'hover_attacks_third', 'hover_front_attacks',
)


def walk(rom, out):
    for name in SCRIPT_TABLES:
        table = out.table(name)
        for i in range(table.count):
            at = table.at(i)
            script = rom.u16(at)
            if script in (0, 0xFFFF):
                raise ValueError('%s, entry %d at %06X: no script' % (name, i, at))
            table.link(at, rom.near(SCRIPT_BANK, script), 'ENEMY_SCRIPTS')
