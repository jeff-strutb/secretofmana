"""The tables of the bosses from the throwing enemy to the shooting one that hold links to scripts in SET_ENEMY_SCRIPTS."""

SCRIPT_BANK = 0xC20000

TABLES = (
    'thrower_moves', 'thrower_near_attacks', 'thrower_far_attacks', 'thrower_middle_attacks',
    'two_part_moves', 'two_part_attacks_first', 'two_part_attacks_second', 'two_part_attacks_third',
    'two_part_angry_first', 'two_part_angry_second', 'two_part_angry_third',
    'skimmer_moves_near', 'skimmer_moves_far', 'skimmer_mode_scripts',
    'skimmer_attacks_0', 'skimmer_attacks_1', 'skimmer_attacks_2', 'skimmer_attacks_3', 'skimmer_attacks_4',
    'leaper_moves', 'leaper_home_moves', 'leaper_outer_moves',
    'leaper_attacks', 'leaper_attacks_well', 'leaper_attacks_second',
    'grabber_moves', 'grabber_attacks_near', 'grabber_attacks_first', 'grabber_attacks_other',
    'phantom_moves_near', 'phantom_moves_far', 'phantom_spare_moves', 'phantom_spare_moves_turned',
    'phantom_attacks', 'phantom_attacks_turned',
    'marksman_attacks_first', 'marksman_right_second', 'marksman_left_second',
    'marksman_off_right_second', 'marksman_off_left_second',
    'marksman_right_third', 'marksman_left_third', 'marksman_off_right_third', 'marksman_off_left_third',
)

# A 0 in these means that the boss has no script for the direction (EnemyPhantomChooseMove).
WITH_GAPS = ('phantom_other_moves', 'phantom_other_moves_turned')


def walk(rom, out):
    for name in TABLES + WITH_GAPS:
        table = out.table(name)
        for i in range(table.count):
            at = table.at(i)
            link = table.u16(at)
            if link == 0 and name not in WITH_GAPS:
                raise ValueError('%s: no script in entry %d at %06X' % (name, i, at))
            table.link(at, rom.near(SCRIPT_BANK, link) if link else None, 'ENEMY_SCRIPTS')
