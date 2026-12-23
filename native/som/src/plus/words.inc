/*
 * words.inc: names and descriptions that are others in a "New Game +".
 *
 * WORDS(FEATURE, table of data/tables.h, number in it, ENGLISH, JAPANESE)
 * Bytes between braces are the game's own signs, in hexadecimal.
 */

/* the spells and what the menu says about them, at the places they always had */
WORDS(SPEED_DOWN_HIT_AND_EVADE_DOWN, spell_description_pointers, 0x02, " TANGLES AND \nLOWERS ACC & EVA.", "てきをもつれ\nさせ、めいちゅうとかいひを下げる")
WORDS(MUD_SABER_REPLACES_STONE_SABER, spell_names, 0x03, "MUD SABER", "マッドセイバー")
WORDS(MUD_SABER_REPLACES_STONE_SABER, spell_description_pointers, 0x03, " WEAPONS GAIN\n THE POWER OF EARTH!", "仲間の武器に\n、だいちのちからをもたせる")
WORDS(HELLFIRE_REPLACES_EXPLODER, spell_names, 0x0D, "HELLFIRE", "ヘルファイア")
WORDS(HELLFIRE_REPLACES_EXPLODER, spell_description_pointers, 0x0D, " BURNS OFF FR\nACTION OF ENEMY HP.", "じごくのほの\nおが、てきのHPをけずる")
WORDS(DUST_FLARE_REPLACES_FIRE_BOUQUET, spell_names, 0x10, "DUST FLARE", "ダストフレア")
WORDS(DUST_FLARE_REPLACES_FIRE_BOUQUET, spell_description_pointers, 0x10, " HOT DUST PET\nRIFIES ENEMY.", "あついスナが\n、てきをせきかさせる")
WORDS(INFERNO_BARRIER_REPLACES_BLAZE_WALL, spell_names, 0x11, "INFERNO BARRIER", "インフェルノバリア")
WORDS(INFERNO_BARRIER_REPLACES_BLAZE_WALL, spell_description_pointers, 0x11, " A WALL OF FI\nRE BURNS ATTACKERS.", "ほのおのカベ\nが、なぐるてきをひダルマにする")
WORDS(LUNAR_MAGIC_CELESTIAL_CASCADE, spell_description_pointers, 0x1A, " CAUSES RANDO\nM EFFECTS.", "てきになにが\nおこるかわからない")
WORDS(HERBAL_BOOST_REPLACES_MOON_ENERGY, spell_names, 0x1D, "HERBAL BOOST", "ハーブブースト")
WORDS(SLEEP_FLOWER_POISON, spell_description_pointers, 0x1E, " CAUSES SLEEP\n & POISON.", "てきをねむら\nせ、どくにもする")
WORDS(BURST_HEALTH_COST, spell_description_pointers, 0x1F, " SELF-EXPLODE\nS TO HARM ENEMIES.", "HPをつかって\nばくはつし、てきをおそう")
WORDS(SHADOW_SABER_REPLACES_EVIL_GATE, spell_names, 0x24, "SHADOW SABER", "シャドウセイバー")
WORDS(SHADOW_SABER_REPLACES_EVIL_GATE, spell_description_pointers, 0x24, " WEAPONS GAIN\n THE POWER TO TAKE MP!", "仲間の武器に\nMPすいとりのちからをもたせる")
WORDS(HELLFIRE_REPLACES_EXPLODER, enemy_names, 0x4A, "Hell Hound", "ヘルハウンド")
WORDS(BLACK_HEX_REPLACES_EVIL_GATE, spell_names, 0x0D, "DISPEL ASH", "ディスペルアッシュ")
WORDS(BLACK_HEX_REPLACES_EVIL_GATE, spell_description_pointers, 0x0D, " TAKES MAGIC \nOFF THE ENEMY.", "てきのまほう\nのこうかをけす")
WORDS(BLACK_HEX_REPLACES_EVIL_GATE, spell_names, 0x26, "BLACK HEX", "ブラックヘクス")
WORDS(BLACK_HEX_REPLACES_EVIL_GATE, spell_description_pointers, 0x26, " LOWERS EVERY\nTHING, AND MORE.", "てきをのろい\n、すべてのちからを下げる")

/* the items */
WORDS(MAGICAL_HERB, thing_names, 0x8C, "Magical Herb", "まほうのハーブ")
WORDS(FAERIE_COCONUT, thing_names, 0x93, "Faerie Coconut", "ようせいのココナッツ")
WORDS(STARDUST_HERB, thing_names, 0x93, "Stardust Herb", "スターダストハーブ")

WORDS(KILLABLE_SNOWMEN, enemy_names, 0x54, "Snowman", "ゆきだるま")
WORDS(FROSTY_THE_FRIENDLY_ALCHEMIST, place_name_pointers, 7, "ice palace", "クリスタルパレス")

WORDS(WALL_FACE_UNCRUSHABLE_BARRELS, enemy_attack_texts, 0x0C, "Moogle Beam", "モーグリビーム")
