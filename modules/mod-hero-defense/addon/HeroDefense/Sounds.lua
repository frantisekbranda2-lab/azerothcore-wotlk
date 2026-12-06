-- Hero Defense: zvuky a hudba.
--
-- Zvuky na pokyn serveru: zprava SND;jmeno. Jmeno z tabulky FILES zahraje zvuk z dat hry, jine jmeno
-- soubor Sounds\jmeno.wav z teto slozky (jen pismena a cislice, at zprava nemuze ukazat jinam; vlastni
-- soubory jsou WAV).
--   SND;Cheer     hraci padla korist z nepritele (HdGame::RollLoot)
--   SND;Illidan   zacala hra, vsem hracum (HdGame::StartGame)
--   SND;Chicken   nekdo napsal do chatu "chicken", vsem hracum (HdChat, hero_defense.cpp)
--   SND;Ready     poslednich 10 s stavebni faze (HdGame::Update)
--   SND;Wave      zacala vlna (HdGame::StartWaveAt)
--   SND;Elite     hrac si do pristi vlny zavolal elitu, vsem hracum (HdGame::CallChampion)
--   SND;Boss...   boss zacal mechaniku (HdBossMechanics::Begin, hd_boss.cpp)
-- Boss: kdyz stav hry (zprava S) rekne, ze bezi boss, zahraje addon jeho rev a pusti hudbu boje,
-- kazdemu bossovi jinou (podle cisla vlny); kdyz boss skonci, hudbu vypne.
-- /hdsound jmeno zahraje zvuk na zkousku, /hdmusic 10 (20, 30) pusti hudbu bosse, /hdmusic ji vypne.
--
-- Cesty do dat hry jsou vzdy cele v jednom retezci: nastroj zmenseneho klienta
-- (tools/klient/zmensit_klienta.js) je v addonu hleda a soubory podle nich necha v datech.

local DIR = "Interface\\AddOns\\HeroDefense\\Sounds\\"

local FILES = {
    Ready        = "Sound\\Interface\\levelup2.wav",                        -- kontrola pripravenosti (ready check)
    Wave         = "Sound\\Interface\\PVPFlagTakenHordeMono.wav",           -- valecny roh
    Elite        = "Sound\\Events\\scourge_horn.wav",                       -- roh Pohromy: elita na zavolani
    BossCharge   = "Sound\\Spells\\BullRush.wav",
    BossSlam     = "Sound\\Spells\\EarthquakeCameraShake.wav",
    BossBoulders = "Sound\\Spells\\BoulderImpact1.wav",
    BossRockets  = "Sound\\Doodad\\FelCannonBalls01.wav",                    -- vystrel pekelneho dela
    BossFlame    = "Sound\\Doodad\\Hellfire_Firewall_01_Var01.wav",          -- pekelny ohen
    BossMines    = "Sound\\Doodad\\G_Mortar.wav",
    BossOverheat = "Sound\\Creature\\FelReaver\\FelReaverPreAggro.wav",       -- poplach Fel Reavera
    BossBreath   = "Sound\\Spells\\FrostBreath.wav",
    BossDeep     = "Sound\\Creature\\FrostWyrm\\FrostWyrmAttackA.wav",        -- rev frost wyrma
    BossWhelps   = "Sound\\Creature\\FrostWyrmPet\\FrostWyrmPet_Clickable01.wav",
}

-- Bossove podle cisla vlny: rev na zacatek boje a hudba po dobu boje (hraje dokola).
local BOSS = {
    [10] = {    -- Velky kodo: bubny ze Zul'Amanu
        roar  = "Sound\\Creature\\KodoBeast\\KodoBeastAggroA.wav",
        music = "Sound\\Music\\ZoneMusic\\ZulAman\\ZA_zulaman_BTL11.mp3",
    },
    [20] = {    -- Fel Reaver: jeho roh a bojova hudba Outlandu
        roar  = "Sound\\Creature\\FelReaver\\FelReaverAggro.wav",
        music = "Sound\\Music\\ZoneMusic\\OutlandGeneral\\OL_ActionWalkUni01.mp3",
    },
    [30] = {    -- Sindragosa: jeji hlas a hudba z Icecrown Citadel
        roar  = "Sound\\Creature\\Sindragosa\\IC_Sindragosa_Aggro01.wav",
        music = "Sound\\Music\\ZoneMusic\\IcecrownRaid\\ir_sindragosa.mp3",
    },
}
-- Boss mimo tabulku (jina vlna, ladeni).
local BOSS_OTHER = {
    roar  = "Sound\\Events\\scourge_horn.wav",
    music = "Sound\\Music\\Musical Moments\\battle\\battle01.mp3",
}

local function split(s, sep)
    local out = {}
    local from = 1
    while true do
        local at = string.find(s, sep, from, true)
        if not at then
            table.insert(out, string.sub(s, from))
            return out
        end
        table.insert(out, string.sub(s, from, at - 1))
        from = at + 1
    end
end

local function Play(name)
    if not name then
        return
    end
    if FILES[name] then
        PlaySoundFile(FILES[name])
    elseif string.find(name, "^%w+$") then
        PlaySoundFile(DIR .. name .. ".wav")
    end
end

-- ---- hudba bosse --------------------------------------------------------------------------------

local music         -- cesta hudby, kterou addon pustil (nil = nehraje)
local stateAt = 0   -- kdy prisel posledni stav hry
local test = false  -- /hdmusic: hudba na zkousku, stav hry ji nevypina

local function BossMusic(wave, roar)
    local boss = wave and (BOSS[wave] or BOSS_OTHER)
    local path = boss and boss.music
    if path == music then
        return
    end
    music = path
    if path then
        PlayMusic(path)
        if roar then
            PlaySoundFile(boss.roar)
        end
    else
        StopMusic()
    end
end

-- Stav hry: S;faze;vlna;vln;odpocet;nepratel;hp;maxhp;boss;hracu;arena;vysledek;ve hre;stavba
local function OnState(f)
    stateAt = GetTime()
    if test then
        return
    end
    if f[2] == "R" and f[9] == "1" and f[13] == "1" then
        BossMusic(tonumber(f[3]) or 0, true)
    else
        BossMusic(nil)
    end
end

local events = CreateFrame("Frame")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 then return end
    if string.sub(arg2, 1, 4) == "SND;" then
        Play(string.sub(arg2, 5))
    elseif string.sub(arg2, 1, 2) == "S;" then
        OnState(split(arg2, ";"))
    end
end)
-- Bez stavu hry (odchod z oblasti hry, odpojeni) hudba bosse do 5 s skonci.
local tick = 0
events:SetScript("OnUpdate", function()
    tick = tick + arg1
    if tick < 1 then return end
    tick = 0
    if music and not test and GetTime() - stateAt >= 5 then
        BossMusic(nil)
    end
end)

SLASH_HDSOUND1 = "/hdsound"
SlashCmdList["HDSOUND"] = function(msg)
    Play(msg ~= "" and msg or "Cheer")
end

SLASH_HDMUSIC1 = "/hdmusic"
SlashCmdList["HDMUSIC"] = function(msg)
    local wave = tonumber(msg)
    test = wave ~= nil
    BossMusic(wave, true)
end
