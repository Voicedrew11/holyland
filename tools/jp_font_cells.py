"""The Japanese disc's font sheet (SLPS-25057's font.tmr): which character each 20 x 20 cell holds. The sheet's two
pictures are its pages: page 0 the low two bits of the indices (the menus' font), page 1 the high two (the messages'
kanji, rows 0 to 22; under them the messages' half-width set, as on the other discs). A glyph code n of the menus'
words (ui/menu_draw.c) and of the messages (font.txc) is cell n % 625 of page n / 625, 25 cells to a row.

Read off the sheet by eye, cell by cell, as the port decodes it (no table on the disc names the characters: the kanji
are in the game's own order). Checked against IPA Mincho drawn in each cell (the look-alikes settled by their
shapes: 廃 not 魔, 臭 not 奥, 干 and 千, 貰 not 貫, 瘴 not 痺) and by reading the game's text through it: the menus'
255 words of the Japanese program (SLPS_250.57's table at 0x329310) and font.txc's messages read as Japanese (which
also settled 繋 and 繁: 繋ぐ, 繁盛). Cell 72 is blank (the messages' full-width space); \x01 marks a cell with no
character. Used by tools/make_full_letters.py.
"""
E = "\x01"  # (an empty cell)
P0 = [
    "0123456789(),.:<>*-+abcde",
    "fghijklmnopqrstuvwxyzABCD",
    "EFGHIJKLMNOPQRSTUVWXYZ" + E * 3,
    "あいうえおかきくけこさしすせそたちつてとなにぬねの",
    "はひふへほまみむめもやゆよらりるれろわをんがぎぐげ",
    "ござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽぁぃぅぇ",
    "ぉゃゅょっアイウエオカキクケコサシスセソタチツテト",
    "ナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲ",
    "ンヴガギグゲゴザジズゼゾダヂヅデドバビブベボパピプ",
    "ペポァィゥェォャュョッ！？、・。「」／ー" + E * 5,
    "攻―表使用撃魔示動移法更話重景行背音果面量変画会回",
    "効右終選前転点斬刺防進値熟経計度土想操盾水合視武助",
    "装風理未殴整験左長聖了下声平体火態替細切詳設退歩補",
    "後上御定作器択状備練力逃生先帰残人出行汲私臭何家戻",
    "手放入墓士死所戦気開地掛像鍵竜毒石者泉兵物見薄真奴",
    "仲来遠征分少呼闇間輪目扉取場護具光怪殺職誰嘘篭鎧腕",
    "思指倒符兜末書錫奥自足恐眠道多命希駄番憑隊我門疲守",
    "一向無図実草大矢薬樹祠継老妖針廃倍本刀復王浮賢導枚",
    "雫精村消主種愚空日病掘当方谷親額父東落聞古金年心集",
    "々都休持彫俺明以医速修訪起外念寝山探振住噂静神伝殿",
    "議省僅編遮様確覚却荒途不購鉱×早売中緒数剣封徐衡今",
    "世離小強屋続調尺元感頂在化言個違閉馴良昔対待跡盤秘",
    "遺難印受口商→近店品立妻機有崖新渡降止欲買決注事劣",
    "←発険橋霧昇加最追採意禁染代乗危溢役壊民師女氷棒炎",
    "国棍敵錆牢短騒素労葉灯骨時冠根幻憐候耐鱗異折爪常費",
]
P1 = [
    "杖癒夫報治母通両連亡随盗息賊安故彼靴色専全遊若岸紅",
    "男子付普紫結蒼黄性娘名郷碧木説二宝好祈路尻貴騎燃鉄",
    "妨森涙狙形冒団壇身宿永格知刃姿置久呑急求邪巣負砦覗",
    "白部届建斥傷困張愛払興勢↑↓妙属洞換旅晶直太床簡緑",
    "謝辺花易祭為側過節寂励丈苦交非程賑尾引飲蔭屈高球扱",
    "込皮与闘肉現片工銀軽頭流製板飛広材的肘鋭堅幅成正内",
    "岩首周縫優天弓凍乱増覆働星射突寄膝溶円完打居削被隠",
    "抗血能毎斧雷焼槌威基界触適熱群犠僧和弾考四角尽激槍",
    "活級投刻黒利爆複隕皇巻悪噴圧清牲慮温価特暗壁貫荷借",
    "舎袋冷台塊串飾幸三飽忘詰伸怖純膚月味徴族狭胸座犯般",
    "囲範煮顔浄呪海標肥運型歓区還破獲飯越吸救痺相去位西",
    "狂失損仮他鎖迎照別偉赤誇保弱比解美巨達眼散官留滅客",
    "着柱房得技願拾辿必怒同盛迷糧礼懐拭泡坑胞羽食偽襲参",
    "構恵営仕南派北貧双英術繋争望要塔究情給資卵処然汚満",
    "次頃収研率束干依瞳棺質再看痛繁架章災返庫便証例牙千",
    "暮野暖奇厄約幾裂旗戒友鍛錬忙鎚只疫遣揃冶忌炉宜預徊",
    "徘市陣割埋至告箱共夢珍枯罪悲貰因悔宮遭捕船叶絶賜魚",
    "腹卿減佇殊逸揮記湧由唯端映断泳始層悶楽穴許央憎横是",
    "憶識原差脅極惜託敗送押畏象語捨走墟股陽苑際倉拝謎輝",
    "描惑栄員微檻志混沌第燭廊司公憂崇脱舟納従築嫌丁帳偏",
    "潰潜吹彷史徨晴己接歴捧期線織皆繰善漂雲影拡組波敬阻",
    "賭逆遅朽巡瘴諸統償勝討魅陸制沖半誓沈響鳴帯五庭容抜",
    "館" + E * 24,
]
def cells():
    """{cell: character} of the sheet's cells that have one: page 0's cells first (0 to 624), page 1's from 625"""
    out = {}
    for page, rows in ((0, P0), (1, P1)):
        for r, row in enumerate(rows):
            assert len(row) == 25, (page, r, len(row))
            for i, c in enumerate(row):
                if c != E:
                    out[page * 625 + r * 25 + i] = c
    return out
