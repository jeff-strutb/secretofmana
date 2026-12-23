/*
 * events.inc: events that are told anew in a "New Game +".
 *
 * EVENT(FEATURE, number, ENGLISH, JAPANESE)
 * EVENT_BY_TOUCH(...)          the same, only for a player who plays by touch
 * The orders of the event stand between braces in hexadecimal, what is said between them as it is read. Of those with the same
 * number the last one that holds counts.
 */

/* the first fight: how blows are blocked */
#define FIRST_FIGHT(english, in_japanese) \
    "{29 FF 50}MAN:Hang on!\n I'll help you!{25 FE 24 1B}" english ",\nwait for an opening,\nthen counterattack!{28 00 51 2A FF 00}", \
    "{29 FF 50}おとこ「まってろ、\nいまたすけてやる!{25 FE 24 1B}" in_japanese "\nあいてのスキをまって\nはんげきするんだ!{28 00 51 2A FF 00}"
EVENT(MANUAL_BLOCK, 0x7FD, FIRST_FIGHT("Hold the R Button to Block", "Rをおしつづけて ふせぎ、"))
EVENT(REVERSE_L_AND_R_HOTKEYS, 0x7FD, FIRST_FIGHT("Hold the L Button to Block", "Lをおしつづけて ふせぎ、"))
EVENT_BY_TOUCH(MANUAL_BLOCK, 0x7FD, FIRST_FIGHT("Hold your hero to Block", "じぶんをおさえて ふせぎ、"))
#undef FIRST_FIGHT

/* The moon palace can be reached before the ship in the desert, and somebody at Karon's Ferry says how. */
EVENT(EARLY_LUNA, 0x2C0,
    "{42 96 1F 12 B9 50}The Moon Palace is just\neast of here, past a pit\nof quicksand.{28 00 52}"
    "It's too wide for me. But\none who charges a weapon\nlong enough might get over!{15 FF}",
    "{42 96 1F 12 B9 50}ここからひがしに、\nルナのすむきゅうでんがあるけど\nすなじごくがジャマなんだ。{28 00 52}"
    "ぼくにはムリだけど\nぶきのちからをうんとためれば\nとびこせるんじゃないかな?{15 FF}")

/* the snowman who heals, and the name of the Ice Palace on its map */
EVENT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x40A, "{42 0B 33 10 50}", "{42 0B 33 10 50}")
EVENT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x623, "{30 FD 00 30 FE 07 17 15}", "{30 FD 00 30 FE 07 17 15}")
EVENT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x636, "{42 26 05 26 37 42 56 34 26 32 16 23}", "{42 26 05 26 37 42 56 34 26 32 16 23}")
/* the sword's orb is taken from the boy when he comes to the snowman, so that he can win it */
EVENT(FARMABLE_SWORD_ORB, 0x42B, "{30 C1 09 27 31}", "{30 C1 09 27 31}")

/* the party does not gather where the whip reaches a post */
EVENT(NO_WHIP_TILE_GATHER, 0x6D7, "{30 03 01 1F 10 00}", "{30 03 01 1F 10 00}")

/* A chest is opened: whoever leads lays hands on it, and it is open at once. It stays closed when the pack has no room. */
#define THE_SAME(orders) orders, orders
EVENT(FASTER_CHEST_OPENING, 0x001, THE_SAME("{4B 00 05 12 10 00 49 80 01 01 10 00 39 80 01 FF 39 80 07 00 38 01 20 04 38 02 20 05}"
    "{4D 00 09 FB 20 09 1F 0C 20 02 00}"))
EVENT(FASTER_CHEST_OPENING, 0x002, THE_SAME("{4B 00 05 12 10 00 3D 80 02 4E 00 09 FB 42 00 34 00 9B 31 80 83 08 32 80 00 08 34 00 80}"
    "{31 80 83 49 80 01 01 02 00 01 34 80 82 08 01 02}"))
EVENT(FASTER_CHEST_OPENING, 0x009, THE_SAME("{3A 00 19 04 02}"))
#undef THE_SAME

/* the shop of the first Neko; and in the fortress the Grand Palace's */
EVENT(NEKO_DISTRIBUTION_NETWORK, 0x088, "{5D 5F 30 FA 01 02}", "{5D 5F 30 FA 01 02}")
EVENT(NEKO_AND_WATTS_IN_FORTRESS, 0x4F1, "{42 4F 1F 13 0F 13 01}", "{42 4F 1F 13 0F 13 01}")

/* In both games: the rope leads to the front door of the ruins. */
EVENT(REPAIRS, 0x554, "{3E 02 CE 00}", "{3E 02 CE 00}")
/* In both games: the whip reaches a post only with a blow that is not charged, which would throw the party off a cliff. */
#define UNLESS_AT_POST "{06 4D 00 06 00 16 FA 42 03 00 16 FA 42 03 2F 16 FA 4D 00 09 04 16 FA 16 FB}"
#define NO_BLOW "{39 00 06 00 31 00 80 08 00}"
EVENT(REPAIRS, 0x6F8, UNLESS_AT_POST, UNLESS_AT_POST)
EVENT(REPAIRS, 0x6FA, NO_BLOW, NO_BLOW)
#undef UNLESS_AT_POST
#undef NO_BLOW

/* The cannons shoot to more places: what each one offers, and the flights that go with it. */
#define PAID "{30 0F 00 24 08 50 5D 5F}"
#define ONE_OF_THREE "{59 08}({58 5A 0A}1{5A 0C}2{5A 0E}3)"
#define TAKE_OFF "{37 32 00 5F 42 0F 1F 10 F8 27 97 24 10 50}"
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0CE,
    "{42 1E 7F 10 D1 42 11 00 10 FB}" PAID " Hi! Our travel special:\n 50 GP a trip!\n"
    "({58 5A 01}Water Palace{5A 0F}Gaia's Navel){5B 10 FF 10 FD 10 FE}",
    "{42 1E 7F 10 D1 42 11 00 10 FB}" PAID "「ぐふふ、いらっしゃい!\n どこ行く?どこでも50ルク!\n"
    "({58 5A 01}みずのしんでん{5A 09}ガイアのヘソ){5B 10 FF 10 FD 10 FE}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0D1,
    "{42 1E 77 29 1E}" PAID " 50 GP a trip! Where to?{28 00 52} 1: Water Palace\n 2: Gaia's Navel\n 3: Upper Land"
    "{59 10}({58 5A 12}1{5A 15}2{5A 18}3 ){5B 10 FF 10 FD 10 FE 10 CD}",
    "{42 1E 77 29 1E}" PAID "「ぐふふ、いらっしゃい!\n どこ行く?どこでも50ルク!{28 00 52} 1:みずのしんでん\n 2:ガイアのヘソ\n 3:上のだいち"
    ONE_OF_THREE "{5B 10 FF 10 FD 10 FE 10 CD}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0CF,
    PAID " Howdy!\n 50 GP a trip!\n({58 5A 01}Potos{5A 07}Gaia's Navel{5A 14}Pandora){5B 10 FF 10 EF 10 F0 10 F1}",
    PAID "「ぐほほ、いら～っしゃ～い!\n どこ行く?どこでも50ルク!{28 00 52} 1:ポトス\n 2:ガイアのヘソ\n 3:パンドーラ"
    ONE_OF_THREE "{5B 10 FF 10 EF 10 F0 10 F1}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0D0,
    PAID " Hand me 50 GP and\n off you fly!\n({58 5A 01}Kakkara{5A 09}Ice Country{5A 15}Potos){5B 10 FF 10 EC 10 ED 10 EE}",
    PAID "「ぐしし、いらっしゃいよん!\n どこ行く?どこでも50ルク!{28 00 52} 1:カッカラさばく\n 2:こおりのくに\n 3:ポトス"
    ONE_OF_THREE "{5B 10 FF 10 EC 10 ED 10 EE}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0E0,
    PAID " Hey! 50 GP, and you're\n out of here!\n({58 5A 01}Matango{5A 0A}Kakkara{5A 13}Pandora){5B 10 FF 10 EA 10 EB 10 E4}",
    PAID "「ぐぴぴ、いらっしゃい!\n どこ行く?どこでも50ルク!{28 00 52} 1:マタンゴ\n 2:カッカラさばく\n 3:パンドーラ"
    ONE_OF_THREE "{5B 10 FF 10 EA 10 EB 10 E4}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0E2,
    PAID " Helloo! 50 GP a ride,\n high up in the sky!\n ({58 5A 03}Kakkara{5A 0C}Ice Country ){5B 10 FF 10 E6 10 F3}",
    PAID "「ぐるる、いらっしゃい!\n どこ行く?どこでも50ルク!\n ({58 5A 02}カッカラ{5A 08}こおりのくに ){5B 10 FF 10 E6 10 F3}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0E4,
    TAKE_OFF " Pandora? Then hold tight!\n{20 FC 1D 33 20 F7 16 13}",
    TAKE_OFF "「パンドーラだね?\n しっかり つかまってよ!\n{20 FC 1D 33 20 F7 16 13}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0EE,
    TAKE_OFF " To Potos with you!\n{20 FC 1D 27 20 F7 16 10}", TAKE_OFF "「ポトスまで ひとっとび!\n{20 FC 1D 27 20 F7 16 10}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0F3,
    TAKE_OFF " Ice Country? Wrap up warm!\n{20 FC 1D 34 20 F7 16 1D}",
    TAKE_OFF "「こおりのくに?\n あたたかくしてね!\n{20 FC 1D 34 20 F7 16 1D}")
#undef PAID
#undef ONE_OF_THREE
#undef TAKE_OFF
