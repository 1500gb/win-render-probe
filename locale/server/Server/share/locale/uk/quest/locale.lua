-- #################################################################
-- ##                                                             ##
-- ##                        LOCALE.LUA                           ##
-- ##                                                             ##
-- ## Background:                                                 ##
-- ##   This file provides Metin2 with one big array!             ##
-- ##   This array contains some configurations values and a lot  ##
-- ##   of strings to translate. Also every quest-file contains   ##
-- ##   string to translate.                                      ##
-- ##                                                             ##
-- ## translate-Way-To-Do:                                        ##
-- ##   We extract everything we need to translate from this file ##
-- ##   into one big "Key = Value"-file. Simple key-value-files   ##
-- ##   can be managed by our localisation-tool.                  ##
-- ##   Also we extract every string out of every .quest-file and ##
-- ##   generate a lots of new keys. These keys are used in the   ##
-- ##   .quest-files.                                             ##
-- ##                                                             ##
-- ##   !! The key-value-file is called 'translate.lua'           ##
-- ##                                                             ##
-- ## The Advantage:                                              ##
-- ##   1) We can easily translate everything with our tool       ##
-- ##   2) We cant create syntax-errors in this file              ##
-- ##   3) We cant create syntax-errors in the quest-files        ##
-- ##   4) We can compare the quest-files between two languages   ##
-- ##      to find differences if something is broken in only     ##
-- ##      country.                                               ##
-- ##                                                             ##
-- #################################################################

locale = {}
locale.man_postfix = c_locale(2690)
locale.woman_postfix = c_locale(4449)
locale.confirm = c_locale(2454)
locale.reward = c_locale(4297)
locale.exp = c_locale(2486)
locale.count_prefix = c_locale(2455)
locale.count_postfix = c_locale(2456)
locale.level = c_locale(2662)
locale.quest_word = c_locale(3484)
locale.complete = c_locale(2453)
locale.start = c_locale(4384)
locale.chat = c_locale(2427)
locale.eliminate_on_begin = c_locale(2475)
locale.eliminate_on_end = c_locale(2476)
locale.yes = c_locale(4473)
locale.no = c_locale(3418)
locale.cancel = c_locale(2426)
locale.gold = c_locale(2585)
locale.need_item_prefix = c_locale(3409)
locale.need_item_postfix = c_locale(3410)
locale.map_name = {
	[1] = c_locale(6441), -- Yongan
	[3] = c_locale(6443), -- County Yayang
	[4] = c_locale(6426), -- County Jungrang
	[6] = c_locale(6438), -- County Miryang
	[21] = c_locale(6445), -- Joan
	[23] = c_locale(6446), -- County Bokjung
	[24] = c_locale(6428), -- County Waryong
	[26] = c_locale(6440), -- County Songpa
	[41] = c_locale(6449), -- Pyungmoo
	[43] = c_locale(6450), -- County Bakra
	[44] = c_locale(6430), -- County Imha
	[46] = c_locale(6442), -- County Daeyami
	[61] = c_locale(2691), -- Mount Sohan
	[62] = c_locale(2692), -- Doyyumhwan
	[63] = c_locale(2693), -- Yongbi Desert
	[64] = c_locale(2694), -- Valley of Seungryong
	[65] = c_locale(1438), -- Hwang Temple
	[66] = c_locale(6485), -- Demon Tower
	[67] = c_locale(6486), -- Ghost Forest
	[68] = c_locale(6487), -- Red Forest
	[69] = c_locale(6479), -- Land of Giants
	[70] = c_locale(6478), -- Snakefield
	[71] = c_locale(6481), -- Spider Dungeon 2
	[72] = c_locale(6482), -- Grotto of Exile
	[73] = c_locale(6483), -- Grotto of Exile 2
	[104] = c_locale(6425), -- Spider Dungeon 1
	[181] = c_locale(6432), -- Castle Milaard
	[182] = c_locale(6434), -- Castle Listhmos
	[183] = c_locale(6436), -- Castle Dendera
	[208] = c_locale(6473), -- Beran-Setaou Dragon's Temple
	[216] = c_locale(6447), -- Devil's Catacomb
	[217] = c_locale(6448), -- Spider Dungeon 3
	[301] = c_locale(6460), -- Cape Dragon Fire
	[302] = c_locale(6461), -- Gautama Cliff
	[303] = c_locale(6462), -- Nephrite Bay
	[304] = c_locale(6463), -- Thunder Mountains
	[351] = c_locale(6467), -- Red Dragon Fortress
	[352] = c_locale(6468), -- Nemere's Watchtower
	[353] = c_locale(6469), -- Enchanted Forest
	[354] = c_locale(6474), -- Temple of the Ochao
	[355] = c_locale(6470), -- Zodiac Temple
	[356] = c_locale(6471), -- Meley's Lair
	[358] = c_locale(6490), -- Ship Defence
}
locale.empire_names = {
	[0] = c_locale(2477),
	[1] = c_locale(2478),
	[2] = c_locale(2479),
	[3] = c_locale(2480),
}

locale.monster_chat = {
	[301] = {
		c_locale(3121),
		c_locale(3122),
		c_locale(3123),
		c_locale(3124),
		c_locale(3125)
	},
	[302] = {
		c_locale(3126),
		c_locale(3127),
		c_locale(3128),
		c_locale(3129),
		c_locale(3130),
		c_locale(3131)
	},
	[303] = {
		c_locale(3132),
		c_locale(3133),
		c_locale(3134),
		c_locale(3135),
		c_locale(3136),
		c_locale(3137)
	},
	[304] = {
		c_locale(3138),
		c_locale(3139),
		c_locale(3140),
		c_locale(3141),
		c_locale(3142),
		c_locale(3143)
	},
	[305] = {
		c_locale(3144),
		c_locale(3145),
		c_locale(3146),
		c_locale(3147),
		c_locale(3148),
		c_locale(3149)
	},
	[306] = {
		c_locale(3150),
		c_locale(3151),
		c_locale(3152),
		c_locale(3153),
		c_locale(3154),
		c_locale(3155)
	},
	[307] = {
		c_locale(3156),
		c_locale(3157),
		c_locale(3158),
		c_locale(3159),
		c_locale(3160),
		c_locale(3161)
	},
	[394] = {
		c_locale(3162),
		c_locale(3163),
		c_locale(3164),
		c_locale(3165),
		c_locale(3166),
		c_locale(3167)
	},
	[401] = {
		c_locale(3168),
		c_locale(3169),
		c_locale(3170),
		c_locale(3171),
		c_locale(3172),
		c_locale(3173)
	},
	[402] = {
		c_locale(3174),
		c_locale(3175),
		c_locale(3176),
		c_locale(3177),
		c_locale(3178),
		c_locale(3179)
	},
	[403] = {
		c_locale(3180),
		c_locale(3181),
		c_locale(3182),
		c_locale(3183),
		c_locale(3184),
		c_locale(3185)
	},
	[404] = {
		c_locale(3186),
		c_locale(3187),
		c_locale(3188),
		c_locale(3189),
		c_locale(3190),
		c_locale(3191)
	},
	[405] = {
		c_locale(3192),
		c_locale(3193),
		c_locale(3019),
		c_locale(3195),
		c_locale(3196),
		c_locale(3196)
	},
	[406] = {
		c_locale(3198),
		c_locale(3199),
		c_locale(3200),
		c_locale(3201),
		c_locale(3202),
		c_locale(3203)
	},
	[491] = {
		c_locale(3204),
		c_locale(3205),
		c_locale(3206),
		c_locale(3207),
		c_locale(3208),
		c_locale(3209)
	},
	[492] = {
		c_locale(3210),
		c_locale(3211),
		c_locale(3212),
		c_locale(3213),
		c_locale(3214),
		c_locale(3215)
	},
	[493] = {
		c_locale(3216),
		c_locale(3217),
		c_locale(3218),
		c_locale(3219),
		c_locale(3220),
		c_locale(3221)
	},
	[494] = {
		c_locale(3222),
		c_locale(3223),
		c_locale(3224),
		c_locale(3225),
		c_locale(3226),
		c_locale(3227)
	},
	[501] = {
		c_locale(3228),
		c_locale(3229),
		c_locale(3230),
		c_locale(3231),
		c_locale(3232),
		c_locale(3233)
	},
	[502] = {
		c_locale(3234),
		c_locale(3235),
		c_locale(3236),
		c_locale(3237),
		c_locale(3239)
	},
	[503] = {
		c_locale(3240),
		c_locale(3241),
		c_locale(3242),
		c_locale(3243),
		c_locale(3244),
		c_locale(3185)
	},
	[504] = {
		c_locale(3246),
		c_locale(3247),
		c_locale(3248),
		c_locale(3250),
		c_locale(3251)
	},
	[601] = {
		c_locale(3252),
		c_locale(3253),
		c_locale(3254),
		c_locale(3255),
		c_locale(3256),
		c_locale(3257)
	},
	[601] = {
		c_locale(3258),
		c_locale(3259),
		c_locale(2878),
		c_locale(3261),
		c_locale(3262),
		c_locale(3263),
		c_locale(3264)
	},
	[603] = {
		c_locale(3265),
		c_locale(3266),
		c_locale(3267),
		c_locale(3268),
		c_locale(3269),
		c_locale(3270)
	},
	[604] = {
		c_locale(3271),
		c_locale(3272),
		c_locale(3273),
		c_locale(3274),
		c_locale(3275),
		c_locale(3276)
	},
	[631] = {
		c_locale(3277),
		c_locale(3278),
		c_locale(3279),
		c_locale(3280),
		c_locale(3281),
		c_locale(3282)
	},
	[632] = {
		c_locale(3283),
		c_locale(3284),
		c_locale(3285),
		c_locale(3286),
		c_locale(3288)
	},
	[633] = {
		c_locale(3289),
		c_locale(3290),
		c_locale(3291),
		c_locale(3292),
		c_locale(3293),
		c_locale(3294)
	},
	[634] = {
		c_locale(3295),
		c_locale(3296),
		c_locale(3297),
		c_locale(3298),
		c_locale(3299),
		c_locale(3300)
	},
	[635] = {
		c_locale(3301),
		c_locale(3302),
		c_locale(3303),
		c_locale(3304),
		c_locale(3305),
		c_locale(3306)
	},
	[636] = {
		c_locale(3307),
		c_locale(3308),
		c_locale(3309),
		c_locale(3310),
		c_locale(3311),
		c_locale(3312)
	},
	[636] = {
		c_locale(3313),
		c_locale(3314),
		c_locale(3315),
		c_locale(3316),
		c_locale(3317),
		c_locale(3318),
		c_locale(3319)
	},
	[691] = {
		c_locale(3320),
		c_locale(3321),
		c_locale(3322),
		c_locale(3323),
		c_locale(3324),
		c_locale(3325)
	},
	[701] = {
		c_locale(3326),
		c_locale(3327),
		c_locale(3328),
		c_locale(3329),
		c_locale(3330),
		c_locale(3331)
	},
	[702] = {
		c_locale(3332),
		c_locale(3333),
		c_locale(3334),
		c_locale(3335),
		c_locale(3337)
	},
	[703] = {
		c_locale(3338),
		c_locale(3332),
		c_locale(3340),
		c_locale(3341),
		c_locale(3342),
		c_locale(3343)
	},
	[704] = {
		c_locale(3332),
		c_locale(3345),
		c_locale(3346),
		c_locale(3347),
		c_locale(3348),
		c_locale(3349)
	},
	[705] = {
		c_locale(3345),
		c_locale(3332),
		c_locale(3352),
		c_locale(3353),
		c_locale(3355)
	},
	[706] = {
		c_locale(3356),
		c_locale(3357),
		c_locale(3358),
		c_locale(3359),
		c_locale(3360),
		c_locale(3361)
	},
	[707] = {
		c_locale(3362),
		c_locale(3332),
		c_locale(3345),
		c_locale(3365),
		c_locale(3366),
		c_locale(3367)
	},
	[791] = {
		c_locale(3368),
		c_locale(3369),
		c_locale(3370),
		c_locale(3371),
		c_locale(3372),
		c_locale(3373)
	},
	[901] = {
		c_locale(3374),
		c_locale(3375),
		c_locale(3376),
		c_locale(3377),
		c_locale(3378)
	},
	[903] = {
		c_locale(2747),
		c_locale(3380),
		c_locale(3381),
		c_locale(3382),
		c_locale(3383),
		c_locale(3384)
	},
	[904] = {
		c_locale(3385),
		c_locale(3386),
		c_locale(3387),
		c_locale(3388),
		c_locale(3390)
	},
	[905] = {
		c_locale(3380),
		c_locale(3392),
		c_locale(3393),
		c_locale(3394),
		c_locale(3395),
		c_locale(3396)
	},
	[906] = {
		c_locale(3397),
		c_locale(3398),
		c_locale(2714),
		c_locale(3400),
		c_locale(3401),
		c_locale(3209)
	},
	[907] = {
		c_locale(3403),
		c_locale(3404),
		c_locale(3405),
		c_locale(3406),
		c_locale(3407),
		c_locale(3408)
	},
	[1001] = {
		c_locale(2706),
		c_locale(2707),
		c_locale(2708),
		c_locale(2709),
		c_locale(2710),
		c_locale(2711)
	},
	[1002] = {
		c_locale(2712),
		c_locale(2713),
		c_locale(2714),
		c_locale(2716)
	},
	[1003] = {
		c_locale(2717),
		c_locale(2718),
		c_locale(2719),
		c_locale(2720),
		c_locale(2721),
		c_locale(2722)
	},
	[1004] = {
		c_locale(2723),
		c_locale(2724),
		c_locale(2725),
		c_locale(2726),
		c_locale(2727),
		c_locale(2728)
	},
	[1035] = {
		c_locale(2729),
		c_locale(2730),
		c_locale(2731),
		c_locale(2732),
		c_locale(2733),
		c_locale(2734)
	},
	[1036] = {
		c_locale(2735),
		c_locale(2736),
		c_locale(2737),
		c_locale(2738),
		c_locale(2740)
	},
	[1037] = {
		c_locale(2741),
		c_locale(2742),
		c_locale(2743),
		c_locale(2744),
		c_locale(2745),
		c_locale(2746)
	},
	[1038] = {
		c_locale(2747),
		c_locale(2748),
		c_locale(2749),
		c_locale(2750),
		c_locale(2752)
	},
	[1039] = {
		c_locale(2753),
		c_locale(2754),
		c_locale(2755),
		c_locale(2756),
		c_locale(2757),
		c_locale(2758)
	},
	[1040] = {
		c_locale(2759),
		c_locale(2760),
		c_locale(2761),
		c_locale(2762),
		c_locale(2763),
		c_locale(2764)
	},
	[1041] = {
		c_locale(2765),
		c_locale(2766),
		c_locale(2767),
		c_locale(2768),
		c_locale(2769),
		c_locale(2770)
	},
	[1091] = {
		c_locale(2771),
		c_locale(2772),
		c_locale(2773),
		c_locale(2774),
		c_locale(2775),
		c_locale(2776)
	},
	[1093] = {
		c_locale(2777),
		c_locale(2778),
		c_locale(2779),
		c_locale(2780),
		c_locale(2781),
		c_locale(2782)
	},
	[1105] = {
		c_locale(2876),
		c_locale(2877),
		c_locale(2878),
		c_locale(2879),
		c_locale(2880),
		c_locale(2881)
	},
	[1106] = {
		c_locale(2882),
		c_locale(2883),
		c_locale(2884),
		c_locale(2885),
		c_locale(2886),
		c_locale(2887)
	},
	[1191] = {
		c_locale(2888),
		c_locale(2889),
		c_locale(2890),
		c_locale(2892),
		c_locale(2893)
	},
	[1301] = {
		c_locale(2894),
		c_locale(2895),
		c_locale(2896),
		c_locale(2897),
		c_locale(2898),
		c_locale(2899)
	},
	[1302] = {
		c_locale(2900),
		c_locale(2901),
		c_locale(2902),
		c_locale(2903),
		c_locale(2904),
		c_locale(2905)
	},
	[1303] = {
		c_locale(2906),
		c_locale(2907),
		c_locale(2908),
		c_locale(2909),
		c_locale(2910),
		c_locale(2911)
	},
	[1305] = {
		c_locale(2912),
		c_locale(2913),
		c_locale(2914),
		c_locale(2915),
		c_locale(2916),
		c_locale(2917)
	},
	[1901] = {
		c_locale(2918),
		c_locale(2919),
		c_locale(2920),
		c_locale(2921),
		c_locale(2922),
		c_locale(2923)
	},
	[2091] = {
		c_locale(3044),
		c_locale(3045),
		c_locale(3046),
		c_locale(3047),
		c_locale(3049)
	},
	[2092] = {
		c_locale(3050),
		c_locale(3051),
		c_locale(3052),
		c_locale(3053),
		c_locale(3054),
		c_locale(3055)
	},
	[2104] = {
		c_locale(3056),
		c_locale(3057),
		c_locale(3058),
		c_locale(3059),
		c_locale(3060),
		c_locale(3061)
	},
	[2105] = {
		c_locale(3062),
		c_locale(3063),
		c_locale(3064),
		c_locale(3066)
	},
	[2106] = {
		c_locale(3067),
		c_locale(3068),
		c_locale(3069),
		c_locale(3070),
		c_locale(3072)
	},
	[2107] = {
		c_locale(3073),
		c_locale(3074),
		c_locale(3075),
		c_locale(3077),
		c_locale(3078)
	},
	[2108] = {
		c_locale(3079),
		c_locale(3080),
		c_locale(3081),
		c_locale(3082),
		c_locale(3083),
		c_locale(3084)
	},
	[2191] = {
		c_locale(3085),
		c_locale(3086),
		c_locale(3088),
		c_locale(3089),
		c_locale(3090)
	},
	[2202] = {
		c_locale(3091),
		c_locale(3092),
		c_locale(3093),
		c_locale(3094),
		c_locale(3095),
		c_locale(3096)
	},
	[2204] = {
		c_locale(3097),
		c_locale(3098),
		c_locale(3100),
		c_locale(3102)
	},
	[2205] = {
		c_locale(3103),
		c_locale(3104),
		c_locale(3105),
		c_locale(3106),
		c_locale(3107),
		c_locale(3108)
	},
	[2206] = {
		c_locale(3109),
		c_locale(3110),
		c_locale(3111),
		c_locale(3112),
		c_locale(3113),
		c_locale(3114)
	},
	[2291] = {
		c_locale(3115),
		c_locale(3116),
		c_locale(3117),
		c_locale(3118),
		c_locale(3119),
		c_locale(3120)
	},
	[20001] = {
		c_locale(2924),
		c_locale(2925),
		c_locale(2926),
		c_locale(2927),
		c_locale(2928)
	},
	[20002] = {
		c_locale(2929),
		c_locale(2930),
		c_locale(2931),
		c_locale(2932),
		c_locale(2933)
	},
	[20003] = {
		c_locale(2934),
		c_locale(2935),
		c_locale(2936),
		c_locale(2937),
		c_locale(2938)
	},
	[20004] = {
		c_locale(2939),
		c_locale(2940),
		c_locale(2941),
		c_locale(2942),
		c_locale(2943)
	},
	[20005] = {
		c_locale(2944),
		c_locale(2945),
		c_locale(2946),
		c_locale(2947),
		c_locale(2948)
	},
	[20006] = {
		c_locale(2949),
		c_locale(2950),
		c_locale(2951),
		c_locale(2952),
		c_locale(2953)
	},
	[20007] = {
		c_locale(2954),
		c_locale(2955),
		c_locale(2956),
		c_locale(2957),
		c_locale(2958)
	},
	[20008] = {
		c_locale(2959),
		c_locale(2960),
		c_locale(2961),
		c_locale(2962),
		c_locale(2963)
	},
	[20009] = {
		c_locale(2964),
		c_locale(2965),
		c_locale(2966),
		c_locale(2967),
		c_locale(2968)
	},
	[20010] = {
		c_locale(2969),
		c_locale(2970),
		c_locale(2971),
		c_locale(2972),
		c_locale(2973)
	},
	[20011] = {
		c_locale(2974),
		c_locale(2975),
		c_locale(2976),
		c_locale(2977),
		c_locale(2978)
	},
	[20012] = {
		c_locale(2979),
		c_locale(2980),
		c_locale(2981),
		c_locale(2982),
		c_locale(2983)
	},
	[20013] = {
		c_locale(2984),
		c_locale(2985),
		c_locale(2986),
		c_locale(2987),
		c_locale(2988)
	},
	[20014] = {
		c_locale(2989),
		c_locale(2990),
		c_locale(2991),
		c_locale(2992),
		c_locale(2993)
	},
	[20015] = {
		c_locale(2994),
		c_locale(2995),
		c_locale(2996),
		c_locale(2997),
		c_locale(2998)
	},
	[20016] = {
		c_locale(2999),
		c_locale(3000),
		c_locale(3001),
		c_locale(3002),
		c_locale(3003)
	},
	[20017] = {
		c_locale(3004),
		c_locale(3005),
		c_locale(3006),
		c_locale(3007),
		c_locale(3008)
	},
	[20018] = {
		c_locale(3009),
		c_locale(3010),
		c_locale(3011),
		c_locale(3012),
		c_locale(3013)
	},
	[20019] = {
		c_locale(3014),
		c_locale(3015),
		c_locale(3016),
		c_locale(3017),
		c_locale(3018)
	},
	[20020] = {
		c_locale(3019),
		c_locale(3020),
		c_locale(3021),
		c_locale(3022),
		c_locale(3023)
	},
	[20021] = {
		c_locale(3024),
		c_locale(3025),
		c_locale(3026),
		c_locale(3027),
		c_locale(3028)
	},
	[20022] = {
		c_locale(3029),
		c_locale(3030),
		c_locale(3031),
		c_locale(3032),
		c_locale(3033)
	},
	[20023] = {
		c_locale(3034),
		c_locale(3035),
		c_locale(3036),
		c_locale(3037),
		c_locale(3038)
	},
	[20024] = {
		c_locale(3039),
		c_locale(3040),
		c_locale(3041),
		c_locale(3042),
		c_locale(3043)
	},
	[11000] = {
		c_locale(2783),
		c_locale(2794),
		c_locale(2805),
		c_locale(2808),
		c_locale(2809),
		c_locale(2810),
		c_locale(2811),
		c_locale(2812),
		c_locale(2813),
		c_locale(2784),
		c_locale(2785),
		c_locale(2786),
		c_locale(2787),
		c_locale(2788),
		c_locale(2789),
		c_locale(2790),
		c_locale(2791),
		c_locale(2792),
		c_locale(2793),
		c_locale(2795),
		c_locale(2796),
		c_locale(2797),
		c_locale(2798),
		c_locale(2799),
		c_locale(2800),
		c_locale(2801),
		c_locale(2802),
		c_locale(2803),
		c_locale(2804),
		c_locale(2806),
		c_locale(2807)
	},
	[11002] = {
		c_locale(2814),
		c_locale(2794),
		c_locale(2805),
		c_locale(2839),
		c_locale(2809),
		c_locale(2810),
		c_locale(2811),
		c_locale(2812),
		c_locale(2844),
		c_locale(2815),
		c_locale(2785),
		c_locale(2786),
		c_locale(2818),
		c_locale(2819),
		c_locale(2820),
		c_locale(2790),
		c_locale(2791),
		c_locale(2792),
		c_locale(2793),
		c_locale(2795),
		c_locale(2796),
		c_locale(2797),
		c_locale(2798),
		c_locale(2799),
		c_locale(2800),
		c_locale(2801),
		c_locale(2802),
		c_locale(2803),
		c_locale(2804),
		c_locale(2806),
		c_locale(2807)
	},
	[11004] = {
		c_locale(2814),
		c_locale(2794),
		c_locale(2805),
		c_locale(2870),
		c_locale(2809),
		c_locale(2810),
		c_locale(2811),
		c_locale(2812),
		c_locale(2813),
		c_locale(2846),
		c_locale(2785),
		c_locale(2786),
		c_locale(2849),
		c_locale(2850),
		c_locale(2820),
		c_locale(2852),
		c_locale(2791),
		c_locale(2792),
		c_locale(2793),
		c_locale(2795),
		c_locale(2796),
		c_locale(2797),
		c_locale(2798),
		c_locale(2799),
		c_locale(2800),
		c_locale(2801),
		c_locale(2802),
		c_locale(2803),
		c_locale(2804),
		c_locale(2806),
		c_locale(2807)
	}
}

special.questscroll = {
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3490),
		c_locale(3489),
		c_locale(3488),
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3523),
		c_locale(3522),
		c_locale(3521),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3529),
		c_locale(3528),
		c_locale(3527),
		1
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3532),
		c_locale(3531),
		c_locale(3530),
		1
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3535),
		c_locale(3534),
		c_locale(3533),
		1
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3538),
		c_locale(3537),
		c_locale(3536),
		1
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3541),
		c_locale(3540),
		c_locale(3539),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3544),
		c_locale(3543),
		c_locale(3542),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3547),
		c_locale(3546),
		c_locale(3545),
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3493),
		c_locale(3492),
		c_locale(3491),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3496),
		c_locale(3495),
		c_locale(3494),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3499),
		c_locale(3498),
		c_locale(3497),
		12
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3502),
		c_locale(3501),
		c_locale(3500),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3505),
		c_locale(3504),
		c_locale(3503),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3508),
		c_locale(3507),
		c_locale(3506),
		13
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3511),
		c_locale(3510),
		c_locale(3509),
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3514),
		c_locale(3513),
		c_locale(3512),
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3517),
		c_locale(3516),
		c_locale(3515),
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		c_locale(3520),
		c_locale(3519),
		c_locale(3518),
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_ANOTHER_EMPIRE,
		c_locale(3526),
		c_locale(3525),
		c_locale(3524),
		4
	}
}

locale.fortune_words = {
	{
		c_locale(2500),
		c_locale(2499)
	},
	{
		c_locale(2502),
		c_locale(2501)
	},
	{
		c_locale(2504),
		c_locale(2503)
	},
	{
		c_locale(2506),
		c_locale(2505)
	},
	{
		c_locale(2508),
		c_locale(2507)
	},
	{
		c_locale(2510),
		c_locale(2509)
	},
	{
		c_locale(2512),
		c_locale(2511)
	}
}

locale.questscroll5 = {}
locale.questscroll5.mission = {
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Aa",
		c_locale(3548),
		c_locale(3550),
		c_locale(3549),
		"8002",
		3
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Aa",
		c_locale(3638),
		c_locale(3640),
		c_locale(3639),
		"8001",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Aa",
		c_locale(3671),
		c_locale(3673),
		c_locale(3672),
		"107",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Aa",
		c_locale(3704),
		c_locale(3706),
		c_locale(3705),
		"106",
		35
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Aa",
		c_locale(3737),
		c_locale(3739),
		c_locale(3738),
		"108",
		40
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Aa",
		c_locale(3761),
		c_locale(3763),
		c_locale(3762),
		"114",
		25,
		"110",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Ab",
		c_locale(3770),
		c_locale(3772),
		c_locale(3771),
		"8004",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Ab",
		c_locale(3803),
		c_locale(3805),
		c_locale(3804),
		"8003",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Ab",
		c_locale(3836),
		c_locale(3838),
		c_locale(3837),
		"109",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ab",
		c_locale(3551),
		c_locale(3553),
		c_locale(3552),
		"111",
		25,
		"112",
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ab",
		c_locale(3584),
		c_locale(3586),
		c_locale(3585),
		"104",
		35,
		"105",
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Ba",
		c_locale(3614),
		c_locale(3616),
		c_locale(3615),
		"304",
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ba",
		c_locale(3617),
		c_locale(3619),
		c_locale(3618),
		"404",
		25,
		"405",
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ba",
		c_locale(3620),
		c_locale(3622),
		c_locale(3621),
		"631",
		30,
		"632",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ba",
		c_locale(3623),
		c_locale(3625),
		c_locale(3624),
		"501",
		30,
		"502",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Bb",
		c_locale(3626),
		c_locale(3628),
		c_locale(3627),
		"8006",
		3
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Bb",
		c_locale(3629),
		c_locale(3631),
		c_locale(3630),
		"8005",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Bb",
		c_locale(3632),
		c_locale(3634),
		c_locale(3633),
		"393",
		10
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Bb",
		c_locale(3635),
		c_locale(3637),
		c_locale(3636),
		"633",
		20,
		"634",
		15
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Bb",
		c_locale(3641),
		c_locale(3643),
		c_locale(3642),
		"5111",
		30,
		"5112",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Bb",
		c_locale(3644),
		c_locale(3646),
		c_locale(3645),
		"5101",
		30,
		"5102",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Bc",
		c_locale(3647),
		c_locale(3649),
		c_locale(3648),
		"494",
		4
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Bc",
		c_locale(3650),
		c_locale(3652),
		c_locale(3651),
		"8007",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Bc",
		c_locale(3653),
		c_locale(3655),
		c_locale(3654),
		"5113",
		15,
		"5114",
		15
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Bc",
		c_locale(3656),
		c_locale(3658),
		c_locale(3657),
		"5103",
		15,
		"5104",
		15
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Ca",
		c_locale(3659),
		c_locale(3661),
		c_locale(3660),
		"8008",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Ca",
		c_locale(3662),
		c_locale(3664),
		c_locale(3663),
		"2001",
		40
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Ca",
		c_locale(3665),
		c_locale(3667),
		c_locale(3666),
		"2002",
		40
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ca",
		c_locale(3668),
		c_locale(3679),
		c_locale(3669),
		"703",
		20,
		"704",
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ca",
		c_locale(3674),
		c_locale(3676),
		c_locale(3675),
		"701",
		30,
		"702",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Ca",
		c_locale(3677),
		c_locale(3679),
		c_locale(3678),
		"706",
		40,
		"707",
		40
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Cb",
		c_locale(3680),
		c_locale(3682),
		c_locale(3681),
		"8009",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cb",
		c_locale(3683),
		c_locale(3685),
		c_locale(3684),
		"2031",
		35,
		"2032",
		35
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cb",
		c_locale(3686),
		c_locale(3688),
		c_locale(3687),
		"2031",
		35,
		"2032",
		35
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cb",
		c_locale(3689),
		c_locale(3691),
		c_locale(3690),
		"2033",
		35,
		"2034",
		35
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Cb",
		c_locale(3692),
		c_locale(3694),
		c_locale(3693),
		"2035",
		40
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Cc",
		c_locale(3695),
		c_locale(3697),
		c_locale(3696),
		"8010",
		2
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cc",
		c_locale(3698),
		c_locale(3700),
		c_locale(3699),
		"2103",
		30,
		"2104",
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cc",
		c_locale(3701),
		c_locale(3703),
		c_locale(3702),
		"1001",
		30,
		"1002",
		20
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cc",
		c_locale(3707),
		c_locale(3709),
		c_locale(3708),
		"1003",
		30,
		"1004",
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cd",
		c_locale(3710),
		c_locale(3718),
		c_locale(3711),
		"5123",
		15,
		"5124",
		15
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Cd",
		c_locale(3713),
		c_locale(3715),
		c_locale(3714),
		"1107",
		25
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cd",
		c_locale(3716),
		c_locale(3718),
		c_locale(3717),
		"5121",
		30,
		"5122",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Cd",
		c_locale(3719),
		c_locale(3721),
		c_locale(3720),
		"1305",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cd",
		c_locale(3722),
		c_locale(3724),
		c_locale(3723),
		"1105",
		35,
		"1106",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Cd",
		c_locale(3725),
		c_locale(3727),
		c_locale(3726),
		"1301",
		45,
		"1302",
		35
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Cd",
		c_locale(3728),
		c_locale(3730),
		c_locale(3729),
		"1101",
		45
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Da",
		c_locale(3731),
		c_locale(3733),
		c_locale(3732),
		"1063",
		45
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Da",
		c_locale(3734),
		c_locale(3736),
		c_locale(3735),
		"1064",
		60
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Da",
		c_locale(3740),
		c_locale(3742),
		c_locale(3741),
		"2201",
		45
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Db",
		c_locale(3743),
		c_locale(3745),
		c_locale(3744),
		"2202",
		45
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Db",
		c_locale(3746),
		c_locale(3748),
		c_locale(3747),
		"2201",
		60,
		"2203",
		40
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Db",
		c_locale(3749),
		c_locale(3751),
		c_locale(3750),
		"2204",
		40
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Db",
		c_locale(3752),
		c_locale(3754),
		c_locale(3753),
		"2205",
		60
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB,
		"Dc",
		c_locale(3755),
		c_locale(3757),
		c_locale(3756),
		"2301",
		30
	},
	{
		QUEST_SCROLL_TYPE_KILL_MOB2,
		"Dc",
		c_locale(3758),
		c_locale(3760),
		c_locale(3759),
		"2302",
		40,
		"2303",
		30
	}
}
locale.questscroll5.reward_exp = {
	["Aa"] = {
		{ 10000, 30 },
		{ 20000, 40 },
		{ 30000, 25 },
		{ 50000, 3 },
		{ 80000, 2 }
	},
	["Ab"] = {
		{ 10000, 20 },
		{ 20000, 30 },
		{ 30000, 35 },
		{ 50000, 10 },
		{ 80000, 5 }
	},
	["Ba"] = {
		{ 20000, 25 },
		{ 30000, 35 },
		{ 50000, 25 },
		{ 80000, 10 },
		{ 100000, 5 }
	},
	["Bb"] = {
		{ 20000, 10 },
		{ 30000, 25 },
		{ 50000, 35 },
		{ 80000, 20 },
		{ 100000, 10 }
	},
	["Bc"] = {
		{ 20000, 5 },
		{ 30000, 15 },
		{ 50000, 35 },
		{ 80000, 30 },
		{ 100000, 15 }
	},
	["Ca"] = {
		{ 30000, 20 },
		{ 50000, 40 },
		{ 100000, 30 },
		{ 150000, 8 },
		{ 200000, 2 }
	},
	["Cb"] = {
		{ 30000, 15 },
		{ 50000, 30 },
		{ 100000, 35 },
		{ 150000, 10 },
		{ 200000, 10 }
	},
	["Cc"] = {
		{ 30000, 10 },
		{ 50000, 15 },
		{ 100000, 35 },
		{ 150000, 25 },
		{ 200000, 15 }
	},
	["Cd"] = {
		{ 30000, 5 },
		{ 50000, 10 },
		{ 100000, 30 },
		{ 150000, 35 },
		{ 200000, 20 }
	},
	["Da"] = {
		{ 30000, 20 },
		{ 50000, 40 },
		{ 100000, 30 },
		{ 150000, 8 },
		{ 200000, 2 }
	},
	["Db"] = {
		{ 30000, 15 },
		{ 50000, 30 },
		{ 100000, 35 },
		{ 150000, 10 },
		{ 200000, 10 }
	},
	["Dc"] = {
		{ 30000, 10 },
		{ 50000, 15 },
		{ 100000, 35 },
		{ 150000, 25 },
		{ 200000, 15 }
	}
}
locale.questscroll5.reward_money = {
	["Aa"] = {
		{ 5000, 30 },
		{ 10000, 40 },
		{ 20000, 25 },
		{ 50000, 3 },
		{ 100000, 2 }
	},
	["Ab"] = {
		{ 5000, 20 },
		{ 10000, 30 },
		{ 20000, 35 },
		{ 50000, 10 },
		{ 100000, 5 }
	},
	["Ba"] = {
		{ 10000, 30 },
		{ 30000, 40 },
		{ 50000, 25 },
		{ 80000, 3 },
		{ 100000, 2 }
	},
	["Bb"] = {
		{ 10000, 20 },
		{ 30000, 30 },
		{ 50000, 35 },
		{ 80000, 10 },
		{ 100000, 5 }
	},
	["Bc"] = {
		{ 10000, 10 },
		{ 30000, 20 },
		{ 50000, 35 },
		{ 80000, 30 },
		{ 100000, 5 }
	},
	["Ca"] = {
		{ 30000, 20 },
		{ 50000, 40 },
		{ 80000, 30 },
		{ 100000, 8 },
		{ 150000, 2 }
	},
	["Cb"] = {
		{30000, 15 },
		{50000, 30 },
		{80000, 35 },
		{100000, 10 },
		{150000, 10 }
	},
	["Cc"] = {
		{ 30000, 10 },
		{ 50000, 15 },
		{ 80000, 35 },
		{ 100000, 25 },
		{ 150000, 10 }
	},
	["Cd"] = {
		{ 30000, 5 },
		{ 50000, 10 },
		{ 80000, 30 },
		{ 100000, 35 },
		{ 150000, 20 }
	},
	["Da"] = {
		{ 30000, 20 },
		{ 50000, 40 },
		{ 80000, 30 },
		{ 100000, 8 },
		{ 150000, 2 }
	},
	["Db"] = {
		{ 30000, 15 },
		{ 50000, 30 },
		{ 80000, 35 },
		{ 100000, 10 },
		{ 150000, 10 }
	},
	["Dc"] = {
		{ 30000, 10 },
		{ 50000, 15 },
		{ 80000, 35 },
		{ 100000, 25 },
		{ 150000, 10 }
	}
}
locale.questscroll5.reward_item = {
	["Aa"] = {
		{ 30053, 1 },
		{ 30072, 1 },
		{ 30071, 1 },
		{ 30003, 1 },
		{ 30023, 1 },
		{ 30038, 1 }
	},
	["Ab"] = {
		{ 30037, 1 },
		{ 30010, 1 },
		{ 30004, 1 },
		{ 30028, 1 },
		{ 30069, 1 },
		{ 30027, 1 },
		{ 30070, 1 }
	},
	["Ba"] = {
		{ 30032, 1 },
		{ 30034, 1 },
		{ 30073, 1 },
		{ 30035, 1 },
		{ 30008, 1 },
		{ 30005, 1 },
		{ 30021, 1 },
		{ 30033, 1 },
		{ 30041, 1 },
		{ 30092, 1 }
	},
	["Bb"] = {
		{ 30074, 1 },
		{ 30076, 1 },
		{ 30056, 1 },
		{ 30057, 1 },
		{ 30006, 1 },
		{ 30077, 1 },
		{ 30030, 1 },
		{ 30058, 1 },
		{ 30025, 1 },
		{ 30055, 1 }
	},
	["Bc"] = {
		{ 30046, 1 },
		{ 30045, 1 },
		{ 30018, 1 },
		{ 30007, 1 },
		{ 30052, 1 },
		{ 30081, 1 },
		{ 30031, 1 },
		{ 30017, 1 },
		{ 30011, 1 }
	},
	["Ca"] = {
		{ 30085, 1 },
		{ 30088, 1 },
		{ 30016, 1 },
		{ 30061, 1 },
		{ 30040, 1 },
		{ 30091, 1 },
		{ 30059, 1 }
	},
	["Cb"] = {
		{ 30060, 1 },
		{ 30039, 1 },
		{ 30042, 1 },
		{ 30009, 1 },
		{ 30079, 1 },
		{ 30075, 1 },
		{ 30022, 1 },
		{ 30087, 1 }
	},
	["Cc"] = {
		{ 30015, 1 },
		{ 30019, 1 },
		{ 30014, 1 },
		{ 30048, 1 },
		{ 30078, 1 },
		{ 30083, 1 },
		{ 30086, 1 },
		{ 30090, 1 },
		{ 30089, 1 }
	},
	["Cd"] = {
		{ 30049, 1 },
		{ 30047, 1 },
		{ 30067, 1 },
		{ 30080, 1 },
		{ 30051, 1 },
		{ 30050, 1 }
	},
	["Da"] = {
		{ 30045, 1 },
		{ 30051, 1 },
		{ 30038, 1 },
		{ 30070, 1 },
		{ 30023, 1 },
		{ 30033, 1 },
		{ 30011, 1 },
		{ 30027, 1 },
		{ 30082, 1 }
	},
	["Db"] = {
		{ 30035, 1 },
		{ 30010, 1 },
		{ 30055, 1 },
		{ 30006, 1 },
		{ 30003, 1 },
		{ 30017, 1 },
		{ 30058, 1 },
		{ 30086, 1 }
	},
	["Dc"] = {
		{ 70048, 15 },
		{ 70050, 15 },
		{ 70051, 15 },
		{ 70102, 5 },
		{ 50513, 5 },
		{ 50301, 20 },
		{ 50302, 15 },
		{ 50303, 10 }
	}
}

locale.quiz = {
	{
		c_locale(3869),
		c_locale(3870),
		c_locale(3871),
		c_locale(3872),
		c_locale(3873),
		c_locale(3874)
	},
	{
		c_locale(3935),
		c_locale(3936),
		c_locale(3937),
		c_locale(3938),
		c_locale(3939),
		c_locale(3940)
	},
	{
		c_locale(4001),
		c_locale(4002),
		c_locale(4003),
		c_locale(4004),
		c_locale(4005),
		c_locale(4006)
	},
	{
		c_locale(4067),
		c_locale(4068),
		c_locale(4069),
		c_locale(4070),
		c_locale(4071),
		c_locale(4072)
	},
	{
		c_locale(4133),
		c_locale(4134),
		c_locale(4135),
		c_locale(4136),
		c_locale(4137),
		c_locale(4138)
	},
	{
		c_locale(4199),
		c_locale(4200),
		c_locale(4201),
		c_locale(4202),
		c_locale(4203),
		c_locale(4204)
	},
	{
		c_locale(4265),
		c_locale(4266),
		c_locale(4267),
		c_locale(4268),
		c_locale(4269),
		c_locale(4270)
	},
	{
		c_locale(4283),
		c_locale(4284),
		c_locale(4285),
		c_locale(4286),
		c_locale(4287),
		c_locale(4288)
	},
	{
		c_locale(4289),
		c_locale(4290),
		c_locale(4291),
		c_locale(4292),
		c_locale(4293),
		c_locale(4294)
	},
	{
		c_locale(3875),
		c_locale(3876),
		c_locale(3877),
		c_locale(3878),
		c_locale(3879),
		c_locale(3880)
	},
	{
		c_locale(3881),
		c_locale(3882),
		c_locale(3883),
		c_locale(3884),
		c_locale(3885),
		c_locale(3886)
	},
	{
		c_locale(3887),
		c_locale(3888),
		c_locale(3889),
		c_locale(3890),
		c_locale(3891),
		c_locale(3892)
	},
	{
		c_locale(3893),
		c_locale(3894),
		c_locale(3895),
		c_locale(3896),
		c_locale(3897),
		c_locale(3898)
	},
	{
		c_locale(3899),
		c_locale(3900),
		c_locale(3901),
		c_locale(3902),
		c_locale(3903),
		c_locale(3904)
	},
	{
		c_locale(3905),
		c_locale(3906),
		c_locale(3907),
		c_locale(3908),
		c_locale(3909),
		c_locale(3910)
	},
	{
		c_locale(3911),
		c_locale(3912),
		c_locale(3913),
		c_locale(3914),
		c_locale(3915),
		c_locale(3916)
	},
	{
		c_locale(3917),
		c_locale(3918),
		c_locale(3919),
		c_locale(3920),
		c_locale(3921),
		c_locale(3922)
	},
	{
		c_locale(3923),
		c_locale(3924),
		c_locale(3925),
		c_locale(3926),
		c_locale(3927),
		c_locale(3928)
	},
	{
		c_locale(3929),
		c_locale(3930),
		c_locale(3931),
		c_locale(3932),
		c_locale(3933),
		c_locale(3934)
	},
	{
		c_locale(3941),
		c_locale(3942),
		c_locale(3943),
		c_locale(3944),
		c_locale(3945),
		c_locale(3946)
	},
	{
		c_locale(3947),
		c_locale(3948),
		c_locale(3949),
		c_locale(3950),
		c_locale(3951),
		c_locale(3952)
	},
	{
		c_locale(3953),
		c_locale(3954),
		c_locale(3955),
		c_locale(3956),
		c_locale(3957),
		c_locale(3958)
	},
	{
		c_locale(3959),
		c_locale(3960),
		c_locale(3961),
		c_locale(3962),
		c_locale(3963),
		c_locale(3964)
	},
	{
		c_locale(3965),
		c_locale(3966),
		c_locale(3967),
		c_locale(3968),
		c_locale(3969),
		c_locale(3970)
	},
	{
		c_locale(3971),
		c_locale(3972),
		c_locale(3973),
		c_locale(3974),
		c_locale(3975),
		c_locale(3976)
	},
	{
		c_locale(3977),
		c_locale(3978),
		c_locale(3979),
		c_locale(3980),
		c_locale(3981),
		c_locale(3982)
	},
	{
		c_locale(3983),
		c_locale(3984),
		c_locale(3985),
		c_locale(3986),
		c_locale(3987),
		c_locale(3988)
	},
	{
		c_locale(3989),
		c_locale(3990),
		c_locale(3991),
		c_locale(3992),
		c_locale(3993),
		c_locale(3994)
	},
	{
		c_locale(3995),
		c_locale(3996),
		c_locale(3997),
		c_locale(3998),
		c_locale(3999),
		c_locale(4000)
	},
	{
		c_locale(4007),
		c_locale(4008),
		c_locale(4009),
		c_locale(4010),
		c_locale(4011),
		c_locale(4012)
	},
	{
		c_locale(4013),
		c_locale(4014),
		c_locale(4015),
		c_locale(4016),
		c_locale(4017),
		c_locale(4018)
	},
	{
		c_locale(4019),
		c_locale(4020),
		c_locale(4021),
		c_locale(4022),
		c_locale(4023),
		c_locale(4024)
	},
	{
		c_locale(4025),
		c_locale(4026),
		c_locale(4027),
		c_locale(4028),
		c_locale(4029),
		c_locale(4030)
	},
	{
		c_locale(4031),
		c_locale(4032),
		c_locale(4033),
		c_locale(4034),
		c_locale(4035),
		c_locale(4036)
	},
	{
		c_locale(4037),
		c_locale(4038),
		c_locale(4039),
		c_locale(4040),
		c_locale(4041),
		c_locale(4042)
	},
	{
		c_locale(4043),
		c_locale(4044),
		c_locale(4045),
		c_locale(4046),
		c_locale(4047),
		c_locale(4048)
	},
	{
		c_locale(4049),
		c_locale(4050),
		c_locale(4051),
		c_locale(4052),
		c_locale(4053),
		c_locale(4054)
	},
	{
		c_locale(4055),
		c_locale(4056),
		c_locale(4057),
		c_locale(4058),
		c_locale(4059),
		c_locale(4060)
	},
	{
		c_locale(4061),
		c_locale(4062),
		c_locale(4063),
		c_locale(4064),
		c_locale(4065),
		c_locale(4066)
	},
	{
		c_locale(4073),
		c_locale(4074),
		c_locale(4075),
		c_locale(4076),
		c_locale(4077),
		c_locale(4078)
	},
	{
		c_locale(4079),
		c_locale(4080),
		c_locale(4081),
		c_locale(4082),
		c_locale(4083),
		c_locale(4084)
	},
	{
		c_locale(4085),
		c_locale(4086),
		c_locale(4087),
		c_locale(4088),
		c_locale(4089),
		c_locale(4090)
	},
	{
		c_locale(4091),
		c_locale(4092),
		c_locale(4093),
		c_locale(4094),
		c_locale(4095),
		c_locale(4096)
	},
	{
		c_locale(4097),
		c_locale(4098),
		c_locale(4099),
		c_locale(4100),
		c_locale(4101),
		c_locale(4102)
	},
	{
		c_locale(4103),
		c_locale(4104),
		c_locale(4105),
		c_locale(4106),
		c_locale(4107),
		c_locale(4108)
	},
	{
		c_locale(4109),
		c_locale(4110),
		c_locale(4111),
		c_locale(4112),
		c_locale(4113),
		c_locale(4114)
	},
	{
		c_locale(4115),
		c_locale(4116),
		c_locale(4117),
		c_locale(4118),
		c_locale(4119),
		c_locale(4120)
	},
	{
		c_locale(4121),
		c_locale(4122),
		c_locale(4123),
		c_locale(4124),
		c_locale(4125),
		c_locale(4126)
	},
	{
		c_locale(4127),
		c_locale(4128),
		c_locale(4129),
		c_locale(4130),
		c_locale(4131),
		c_locale(4132)
	},
	{
		c_locale(4139),
		c_locale(4140),
		c_locale(4141),
		c_locale(4142),
		c_locale(4143),
		c_locale(4144)
	},
	{
		c_locale(4145),
		c_locale(4146),
		c_locale(4147),
		c_locale(4148),
		c_locale(4149),
		c_locale(4150)
	},
	{
		c_locale(4151),
		c_locale(4152),
		c_locale(4153),
		c_locale(4154),
		c_locale(4155),
		c_locale(4156)
	},
	{
		c_locale(4157),
		c_locale(4158),
		c_locale(4159),
		c_locale(4160),
		c_locale(4161),
		c_locale(4162)
	},
	{
		c_locale(4163),
		c_locale(4164),
		c_locale(4165),
		c_locale(4166),
		c_locale(4167),
		c_locale(4168)
	},
	{
		c_locale(4169),
		c_locale(4170),
		c_locale(4171),
		c_locale(4172),
		c_locale(4173),
		c_locale(4174)
	},
	{
		c_locale(4175),
		c_locale(4176),
		c_locale(4177),
		c_locale(4178),
		c_locale(4179),
		c_locale(4180)
	},
	{
		c_locale(4181),
		c_locale(4182),
		c_locale(4183),
		c_locale(4184),
		c_locale(4185),
		c_locale(4186)
	},
	{
		c_locale(4187),
		c_locale(4188),
		c_locale(4189),
		c_locale(4190),
		c_locale(4191),
		c_locale(4192)
	},
	{
		c_locale(4193),
		c_locale(4194),
		c_locale(4195),
		c_locale(4196),
		c_locale(4197),
		c_locale(4198)
	},
	{
		c_locale(4205),
		c_locale(4206),
		c_locale(4207),
		c_locale(4208),
		c_locale(4209),
		c_locale(4210)
	},
	{
		c_locale(4211),
		c_locale(4212),
		c_locale(4213),
		c_locale(4214),
		c_locale(4215),
		c_locale(4216)
	},
	{
		c_locale(4217),
		c_locale(4218),
		c_locale(4219),
		c_locale(4220),
		c_locale(4221),
		c_locale(4222)
	},
	{
		c_locale(4223),
		c_locale(4224),
		c_locale(4225),
		c_locale(4226),
		c_locale(4227),
		c_locale(4228)
	},
	{
		c_locale(4229),
		c_locale(4230),
		c_locale(4231),
		c_locale(4232),
		c_locale(4233),
		c_locale(4234)
	},
	{
		c_locale(4235),
		c_locale(4236),
		c_locale(4237),
		c_locale(4238),
		c_locale(4239),
		c_locale(4240)
	},
	{
		c_locale(4241),
		c_locale(4242),
		c_locale(4243),
		c_locale(4244),
		c_locale(4245),
		c_locale(4246)
	},
	{
		c_locale(4247),
		c_locale(4248),
		c_locale(4249),
		c_locale(4250),
		c_locale(4251),
		c_locale(4252)
	},
	{
		c_locale(4253),
		c_locale(4254),
		c_locale(4255),
		c_locale(4256),
		c_locale(4257),
		c_locale(4258)
	},
	{
		c_locale(4259),
		c_locale(4260),
		c_locale(4261),
		c_locale(4262),
		c_locale(4263),
		c_locale(4264)
	},
	{
		c_locale(4271),
		c_locale(4272),
		c_locale(4273),
		c_locale(4274),
		c_locale(4275),
		c_locale(4276)
	},
	{
		c_locale(4277),
		c_locale(4278),
		c_locale(4279),
		c_locale(4280),
		c_locale(4281),
		c_locale(4282)
	}
}

locale.GM_SKILL_NAME_DICT = {
	[1] = c_locale(2513),
	[2] = c_locale(2524),
	[3] = c_locale(2535),
	[4] = c_locale(2546),
	[5] = c_locale(2557),
	[6] = c_locale(2552),
	[16] = c_locale(2568),
	[17] = c_locale(2579),
	[18] = c_locale(2583),
	[19] = c_locale(2584),
	[20] = c_locale(2514),
	[21] = c_locale(2553),
	[31] = c_locale(2515),
	[32] = c_locale(2516),
	[33] = c_locale(2517),
	[34] = c_locale(2518),
	[35] = c_locale(2519),
	[36] = c_locale(2554),
	[46] = c_locale(2520),
	[47] = c_locale(2521),
	[48] = c_locale(2522),
	[49] = c_locale(2523),
	[50] = c_locale(2525),
	[51] = c_locale(2555),
	[61] = c_locale(2526),
	[62] = c_locale(2527),
	[63] = c_locale(2528),
	[64] = c_locale(2529),
	[65] = c_locale(2530),
	[66] = c_locale(2531),
	[76] = c_locale(2532),
	[77] = c_locale(2533),
	[78] = c_locale(2534),
	[79] = c_locale(2536),
	[80] = c_locale(2537),
	[81] = c_locale(2538),
	[91] = c_locale(2539),
	[92] = c_locale(2540),
	[93] = c_locale(2541),
	[94] = c_locale(2542),
	[95] = c_locale(2543),
	[96] = c_locale(2544),
	[106] = c_locale(2545),
	[107] = c_locale(2547),
	[108] = c_locale(2548),
	[109] = c_locale(2549),
	[110] = c_locale(2550),
	[111] = c_locale(2551),
	[170] = c_locale(2556),
	[171] = c_locale(2558),
	[172] = c_locale(2559),
	[173] = c_locale(2560),
	[174] = c_locale(2561),
	[175] = c_locale(2562),
	[221] = c_locale(2563),
	[222] = c_locale(2564),
	[223] = c_locale(2565),
	[224] = c_locale(2566),
	[225] = c_locale(2567),
	[226] = c_locale(2569),
	[227] = c_locale(2570),
	[228] = c_locale(2571),
	[229] = c_locale(2572),
	[236] = c_locale(2573),
	[237] = c_locale(2574),
	[238] = c_locale(2575),
	[239] = c_locale(2576),
	[240] = c_locale(2577),
	[241] = c_locale(2578),
	[242] = c_locale(2580),
	[243] = c_locale(2581),
	[244] = c_locale(2582)
}

locale.guild_pve_levels = { 21, 24, 27, 30 }
locale.guild_pve = {
	[21] = {
		name = c_locale(11843), keys = 1, boss = 6500, guild_exp = 30000, mh = 150,
		regen = { steps = 3, on_remaining_monsters = 50, file = "data/dungeon/guild_pve/21/regen%d.txt", count = 8 },
		boss_regen = { on_remaining_monsters = 5, file = "data/dungeon/guild_pve/21/boss%d.txt", count = 3 }
	},
	[24] = {
		name = c_locale(11844), keys = 3, boss = 6501, guild_exp = 30000, mh = 200,
		regen = { steps = 3, on_remaining_monsters = 50, file = "data/dungeon/guild_pve/24/regen%d.txt", count = 8 },
		boss_regen = { on_remaining_monsters = 5, file = "data/dungeon/guild_pve/21/boss%d.txt", count = 3 }
	},
	[27] = {
		name = c_locale(11845), keys = 5, boss = 6502, guild_exp = 40000, mh = 250,
		regen = { steps = 3, on_remaining_monsters = 50, file = "data/dungeon/guild_pve/27/regen%d.txt", count = 8 },
		boss_regen = { on_remaining_monsters = 5, file = "data/dungeon/guild_pve/21/boss%d.txt", count = 3 }
	},
	[30] = {
		name = c_locale(11846), keys = 7, boss = 6503, guild_exp = 40000, mh = 300,
		regen = { steps = 3, on_remaining_monsters = 50, file = "data/dungeon/guild_pve/30/regen%d.txt", count = 8 },
		boss_regen = { on_remaining_monsters = 5, file = "data/dungeon/guild_pve/21/boss%d.txt", count = 3 }
	},
}
locale.guild_pve_exit = {
	[1] = { x = 162600, y = 17100, map_index = 4 },
	[2] = { x = 204500, y = 23600, map_index = 24 },
	[3] = { x = 258800, y = 24000, map_index = 44 }
}
