-- Hero Defense: responzivni rozlozeni oken. Nacita se posledni (po vsech oknech, v .toc za nimi).
--
-- Pravidla:
--   * kazde okno drzi od kraje obrazovky stejny odstup MARGIN, okna od sebe aspon GAP;
--   * vychozi polohy jsou dane vzhledem ke krajum obrazovky a k sousednim oknum, takze sedi pri
--     kazdem rozliseni a velikosti okna hry (zmena se pozna a rozlozeni se prepocita samo);
--   * okno jde presunout tazenim levym tlacitkem; po pusteni se prichyti ke kraji obrazovky
--     nebo k sousednimu oknu (s odstupem) a nikdy nezustane pres jine okno (posune se na
--     nejblizsi volne misto). Poloha se pamatuje (SavedVariables HeroDefenseDB) vuci nejblizsimu
--     kraji obrazovky;
--   * kdyz se okna na obrazovku nevejdou podle svych poloh (male rozliseni, okno se zvetsi,
--     objevi se dalsi), posunou se ta s nizsi prioritou (poradi v ENTRIES) na nejblizsi volne misto;
--   * dialogy (talenty, postava, konec hry) se jen drzi v okrajich, prekryvat smi (jsou nahore).
-- /hdui reset vrati vychozi rozlozeni, /hdui lock zamkne (a odemkne) presouvani,
-- /hdui scale N nastavi velikost celeho UI v % (vychozi 85).
--
-- Pocita se s "viditelnym" obdelnikem okna: vcetne zlateho banneru nadpisu, ktery presahuje
-- HEADER px nad ram okna, u spodni listy i s listou jednotek nad ni.

local MARGIN = 12   -- odstup od kraje obrazovky
local GAP = 10      -- odstup oken od sebe
local SNAP = 24     -- na jakou vzdalenost se okno pri pusteni prichyti
local HEADER = HD_SKIN_HEADER or 13     -- o kolik presahuje stitek nadpisu nad ram okna (Skin.lua)
local LAYOUT_VERSION = 4

-- ---- viditelne obdelniky ------------------------------------------------------------------

local function Scale(f)
    return f:GetEffectiveScale() / UIParent:GetEffectiveScale()
end

-- Odsazeni viditelneho obdelniku od ramu okna (kladne = presahuje ven): vlevo, vpravo, nahore, dole.
local function HeaderInsets(f)
    return 0, 0, HEADER, 0
end

local function NoInsets(f)
    return 0, 0, 0, 0
end

-- Okno WoW predelane v Blizzard.lua (batoh): viditelna je jen oblast kolem obsahu (f.hdArea) s bannerem
-- nadpisu, ram okna je vetsi nebo posunuty. Zaporne odsazeni = viditelna cast je uvnitr ramu.
local function AreaInsets(f)
    local a = f.hdArea
    if a and a:GetLeft() and a:GetRight() and a:GetTop() and a:GetBottom() and f:GetLeft() then
        local s = Scale(f)
        return (f:GetLeft() - a:GetLeft()) * s, (a:GetRight() - f:GetRight()) * s,
               (a:GetTop() - f:GetTop()) * s + HEADER, (f:GetBottom() - a:GetBottom()) * s
    end
    return 0, 0, HEADER, 0
end

-- Spodni lista: nad ni pruh XP a lista jednotek (s bannerem), jeden blok (Layout.lua).
local function ActionInsets(f)
    local bar = HeroDefenseTowerBar
    if bar and bar:IsShown() and bar:GetTop() and f:GetTop() then
        return 0, 0, (bar:GetTop() - f:GetTop()) * Scale(f) + HEADER, 0
    end
    return 0, 0, 0, 0
end

-- Okenko s goldy: pod nim tlacitko Pokladnice (HeroDefense.lua, jen ve hre), jeden blok.
local function GoldInsets(f)
    local b = HeroDefenseInvest
    if b and b:IsShown() and b:GetBottom() and f:GetBottom() then
        return 0, 0, HEADER, (f:GetBottom() - b:GetBottom()) * Scale(f)
    end
    return 0, 0, HEADER, 0
end

-- ---- seznam oken a vychozi polohy -----------------------------------------------------------
-- def(W, H, w, h, R) vrati levy horni roh viditelneho obdelniku (souradnice UIParent, y nahoru);
-- R = uz rozmistena okna (jmeno -> {l, r, t, b}). Poradi = priorita pri nedostatku mista.

local ENTRIES = {
    { name = "HeroDefenseHeroFrame",
      def = function(W, H) return MARGIN, H - MARGIN end },
    { name = "HeroDefenseBar",
      def = function(W, H, w) return (W - w) / 2, H - MARGIN end },
    -- Docasny panel bosse (Unit.lua): pod listou hradu, na stred.
    { name = "HeroDefenseBossBar",
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseBar
          if o then return (o.l + o.r - w) / 2, o.b - GAP end
          return (W - w) / 2, H - 140
      end },
    -- Hlasovani o pauze (Pause.lua): pod listou hradu (a panelem bosse), na stred.
    { name = "HeroDefensePauseVote",
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseBar
          if o then return (o.l + o.r - w) / 2, o.b - GAP end
          return (W - w) / 2, H - 140
      end },
    { name = "HeroDefenseMinimap",
      def = function(W, H, w) return W - MARGIN - w, H - MARGIN end },
    { name = "HeroDefenseActionPanel", insets = ActionInsets,
      def = function(W, H, w, h) return (W - w) / 2, MARGIN + h end },
    { name = "HeroDefenseChatPanel",
      def = function(W, H, w, h) return MARGIN, MARGIN + h end },
    { name = "HeroDefenseGold", insets = GoldInsets,
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseBar
          if o then return o.r + GAP, o.t end
          return W / 2 + 250, H - MARGIN
      end },
    { name = "HeroDefenseCamera",
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseBar
          if o then return o.l - GAP - w, o.t end
          return W / 2 - 250 - w, H - MARGIN
      end },
    { name = "HeroDefenseNextWave",
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseMinimap
          if o then return o.r - w, o.b - GAP end
          return W - MARGIN - w, H - 240
      end },
    { name = "HeroDefenseLobbyInfo",
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseHeroFrame
          if o then return o.l, o.b - GAP end
          return MARGIN, H - 130
      end },
    -- Poskozeni (Meter.lua): u praveho kraje pod nahledem dalsi vlny.
    { name = "HeroDefenseMeter",
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseNextWave or R.HeroDefenseMinimap
          if o then return W - MARGIN - w, o.b - GAP end
          return W - MARGIN - w, H / 2 + h / 2
      end },
    -- Lobby / statistiky: pravy dolni roh.
    { name = "HeroDefenseStats",
      def = function(W, H, w, h)
          return W - MARGIN - w, MARGIN + h
      end },
    -- Tlacitko "Nove kouzlo" (Spellbook.lua): na stred tesne nad spodni listou (i s listou jednotek).
    -- Pevne (tlacitko se netaha, klik ho jen otevre).
    { name = "HeroDefenseNewSpell", fixed = true, insets = NoInsets,
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseActionPanel
          if o then return (o.l + o.r - w) / 2, o.t + GAP + h end
          return (W - w) / 2, 190 + h
      end },
    { name = "HeroDefenseTowerPanel",
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseActionPanel
          local n = R.HeroDefenseNewSpell
          if n and HeroDefenseNewSpell:IsShown() then o = n end
          if o then return (o.l + o.r - w) / 2, o.t + GAP + h end
          return (W - w) / 2, 330 + h
      end },
    -- Batoh (okno WoW ContainerFrame1): u praveho kraje nad statistikami. Klient ho jinak kotvi do
    -- praveho dolniho rohu, pres statistiky. Dalsi otevrene tasky drzi klient nad nim.
    { name = "ContainerFrame1", insets = AreaInsets,
      def = function(W, H, w, h, R)
          local o = R.HeroDefenseStats
          if o and HeroDefenseStats and HeroDefenseStats:IsShown() then
              return W - MARGIN - w, o.t + GAP + h
          end
          return W - MARGIN - w, MARGIN + h
      end },
    -- Spolecna banka (Bank.lua): vlevo vedle batohu, z jednoho do druheho se presouva.
    { name = "HeroDefenseBankFrame",
      def = function(W, H, w, h, R)
          local o = R.ContainerFrame1
          if o and ContainerFrame1 and ContainerFrame1:IsShown() then
              return o.l - GAP - w, o.t
          end
          return W - MARGIN - w, (H + h) / 2
      end },
    { name = "HeroDefenseResults", dialog = true,
      def = function(W, H, w, h) return (W - w) / 2, (H + h) / 2 + 60 end },
    { name = "HeroDefenseTalentFrame", dialog = true,
      def = function(W, H, w, h) return (W - w) / 2, (H + h) / 2 + 30 end },
    { name = "HeroDefenseCharacterFrame", dialog = true,
      def = function(W, H, w, h) return MARGIN, (H + h) / 2 end },
    -- Vyvojarske okno (Dev.lua, /hdcheat): na stred.
    { name = "HeroDefenseDev", dialog = true,
      def = function(W, H, w, h) return (W - w) / 2, (H + h) / 2 + 20 end },
}

local byName = {}
for _, e in pairs(ENTRIES) do
    if not e.insets then e.insets = HeaderInsets end
    byName[e.name] = e
end

-- ---- geometrie ----------------------------------------------------------------------------

-- Skutecny obdelnik UIParent (roztazeny na celou obrazovku). GetWidth/GetHeight vraci velikost
-- zadanou pri vytvoreni, pokud nejaka je (v Benille velikost okna pri startu), ne aktualni.
local function Screen()
    local l, r, t, b = UIParent:GetLeft(), UIParent:GetRight(), UIParent:GetTop(), UIParent:GetBottom()
    if l and r and t and b and r > l and t > b then
        return r - l, t - b
    end
    if GetScreenWidth then
        return GetScreenWidth(), GetScreenHeight()    -- v jednotkach UIParent
    end
    return UIParent:GetWidth(), UIParent:GetHeight()
end

-- Velikost viditelneho obdelniku (jednotky UIParent).
local function VisSize(e, f)
    local il, ir, it, ib = e.insets(f)
    local s = Scale(f)
    return f:GetWidth() * s + il + ir, f:GetHeight() * s + it + ib
end

-- Aktualni viditelny obdelnik okna podle jeho polohy na obrazovce.
local function CurrentRect(e, f)
    local l, r, t, b = f:GetLeft(), f:GetRight(), f:GetTop(), f:GetBottom()
    if not (l and r and t and b) then return nil end
    local s = Scale(f)
    local il, ir, it, ib = e.insets(f)
    return { l = l * s - il, r = r * s + ir, t = t * s + it, b = b * s - ib }
end

local function Overlaps(a, b)
    return a.l < b.r + GAP - 0.5 and a.r > b.l - GAP + 0.5 and a.b < b.t + GAP - 0.5 and a.t > b.b - GAP + 0.5
end

-- Levy horni roh posunuty do okraju obrazovky.
local function Clamp(l, t, w, h, W, H)
    l = math.max(MARGIN, math.min(l, W - MARGIN - w))
    t = math.min(H - MARGIN, math.max(t, MARGIN + h))
    return l, t
end

local function Fits(l, t, w, h, W, H, placed)
    if l < MARGIN - 0.5 or l + w > W - MARGIN + 0.5 or t > H - MARGIN + 0.5 or t - h < MARGIN - 0.5 then
        return false
    end
    local a = { l = l, r = l + w, t = t, b = t - h }
    for _, o in pairs(placed) do
        if Overlaps(a, o) then return false end
    end
    return true
end

-- Nejblizsi volne misto pro obdelnik w x h s levym hornim rohem co nejbliz (l, t): kandidati jsou
-- polohy tesne vedle (s odstupem) kazdeho jiz umisteneho okna a u kraju obrazovky.
local function Resolve(l, t, w, h, placed)
    local W, H = Screen()
    l, t = Clamp(l, t, w, h, W, H)
    if Fits(l, t, w, h, W, H, placed) then return l, t end
    local xs = { l, MARGIN, W - MARGIN - w }
    local ys = { t, H - MARGIN, MARGIN + h }
    for _, o in pairs(placed) do
        table.insert(xs, o.r + GAP)
        table.insert(xs, o.l - GAP - w)
        table.insert(ys, o.b - GAP)
        table.insert(ys, o.t + GAP + h)
    end
    -- Volne misto nejbliz; kdyz neni nikde (obrazovka je na vsechna okna moc mala), misto
    -- s nejmensim prekryvem, aspon v okrajich.
    local bestL, bestT, bestO, bestD
    for _, x in pairs(xs) do
        for _, y in pairs(ys) do
            local cx, cy = Clamp(x, y, w, h, W, H)
            local a = { l = cx, r = cx + w, t = cy, b = cy - h }
            local over = 0
            for _, o in pairs(placed) do
                local ox = math.min(a.r, o.r + GAP) - math.max(a.l, o.l - GAP)
                local oy = math.min(a.t, o.t + GAP) - math.max(a.b, o.b - GAP)
                if ox > 0.5 and oy > 0.5 then over = over + ox * oy end
            end
            local d = (cx - l) * (cx - l) + (cy - t) * (cy - t)
            if not bestO or over < bestO or (over == bestO and d < bestD) then
                bestL, bestT, bestO, bestD = cx, cy, over, d
            end
        end
    end
    return bestL, bestT
end

-- Posadi okno tak, aby levy horni roh viditelneho obdelniku byl v (l, t).
local function Apply(e, f, l, t)
    local il, ir, it, ib = e.insets(f)
    local s = Scale(f)
    f:ClearAllPoints()
    f:SetPoint("TOPLEFT", UIParent, "BOTTOMLEFT", (l + il) / s, (t - it) / s)
    -- Jen u presouvatelnych oken (pevne, napr. HeroDefenseNewSpell: "not movable or resizable").
    if f.SetUserPlaced and f:IsMovable() then f:SetUserPlaced(false) end
end

-- ---- ulozene polohy -------------------------------------------------------------------------
-- {bod, x, y}: bod obrazovky (TOPLEFT, TOP, RIGHT...; leva/prava tretina = LEFT/RIGHT, jinak na
-- stred; horni/dolni pulka = TOP/BOTTOM) a odsazeni stejneho bodu viditelneho obdelniku od nej.

local function DB()
    if not HeroDefenseDB then HeroDefenseDB = {} end
    if not HeroDefenseDB.pos then HeroDefenseDB.pos = {} end
    return HeroDefenseDB
end

local function Save(name, l, t, w, h)
    local W, H = Screen()
    local cx, cy = l + w / 2, t - h / 2
    local hp, x
    if cx < W / 3 then hp, x = "LEFT", l
    elseif cx > W * 2 / 3 then hp, x = "RIGHT", l + w - W
    else hp, x = "", cx - W / 2 end
    local vp, y
    if cy >= H / 2 then vp, y = "TOP", t - H else vp, y = "BOTTOM", t - h end
    DB().pos[name] = { vp .. hp, math.floor(x + 0.5), math.floor(y + 0.5) }
end

local function Saved(name, w, h)
    local p = HeroDefenseDB and HeroDefenseDB.pos and HeroDefenseDB.pos[name]
    if not (p and type(p[1]) == "string") then return nil end
    local W, H = Screen()
    local point, x, y = p[1], p[2], p[3]
    local l, t
    if string.find(point, "LEFT") then l = x
    elseif string.find(point, "RIGHT") then l = W + x - w
    else l = W / 2 + x - w / 2 end
    if string.find(point, "TOP") then t = H + y else t = y + h end
    return l, t
end

-- ---- rozlozeni ------------------------------------------------------------------------------

local dragging = nil    -- jmeno prave tazeneho okna (to se nerozmistuje)
local pending = nil     -- jmeno okna, ktere se ukaze hned po rozlozeni (batoh): pocita se jako viditelne

local function Relayout()
    local W, H = Screen()
    if not W or W <= 0 then return end
    local R, placed = {}, {}
    for _, e in pairs(ENTRIES) do
        local f = getglobal(e.name)
        if f and e.name ~= dragging then
            local w, h = VisSize(e, f)
            local l, t
            if not e.fixed then l, t = Saved(e.name, w, h) end
            if not l then l, t = e.def(W, H, w, h, R) end
            local shown = f:IsShown() or e.name == pending
            if shown and not e.dialog then
                l, t = Resolve(l, t, w, h, placed)
            else
                l, t = Clamp(l, t, w, h, W, H)
            end
            Apply(e, f, l, t)
            local r = { l = l, r = l + w, t = t, b = t - h }
            R[e.name] = r
            if shown and not e.dialog then table.insert(placed, r) end
        end
    end
end

-- Po pusteni tazeneho okna: prichytit ke kraji nebo sousedovi, vytlacit z jinych oken, ulozit.
local function Drop(e, f)
    local c = CurrentRect(e, f)
    if not c then return end
    local W, H = Screen()
    local w, h = c.r - c.l, c.t - c.b
    local others = {}
    if not e.dialog then
        for _, o in pairs(ENTRIES) do
            local g = getglobal(o.name)
            if o ~= e and g and g:IsShown() and not o.dialog then
                local r = CurrentRect(o, g)
                if r then table.insert(others, r) end
            end
        end
    end
    -- Prichyceni: nejblizsi kandidat do SNAP px, v kazde ose zvlast.
    local function Pick(v, cands)
        local best, bd = v, SNAP
        for _, x in pairs(cands) do
            local d = math.abs(x - v)
            if d < bd then best, bd = x, d end
        end
        return best
    end
    local xs = { MARGIN, W - MARGIN - w, (W - w) / 2 }
    local ys = { H - MARGIN, MARGIN + h }
    for _, o in pairs(others) do
        -- Jen sousedi blizko v druhe ose (jinak by se okno chytalo na dalku).
        if c.b < o.t + GAP + SNAP and c.t > o.b - GAP - SNAP then
            table.insert(xs, o.r + GAP)         -- vedle souseda
            table.insert(xs, o.l - GAP - w)
            table.insert(ys, o.t)               -- zarovnane s nim nahore nebo dole
            table.insert(ys, o.b + h)
        end
        if c.l < o.r + GAP + SNAP and c.r > o.l - GAP - SNAP then
            table.insert(ys, o.b - GAP)         -- pod nebo nad sousedem
            table.insert(ys, o.t + GAP + h)
            table.insert(xs, o.l)               -- zarovnane s nim vlevo nebo vpravo
            table.insert(xs, o.r - w)
        end
    end
    local l, t = Pick(c.l, xs), Pick(c.t, ys)
    if e.dialog then
        l, t = Clamp(l, t, w, h, W, H)
    else
        l, t = Resolve(l, t, w, h, others)
    end
    Save(e.name, l, t, w, h)
    Apply(e, f, l, t)
end

local function Locked()
    return HeroDefenseDB and HeroDefenseDB.locked
end

local function StartDrag(e, f)
    if Locked() or e.fixed then return end
    dragging = e.name
    f:StartMoving()
end

local function StopDrag(e, f)
    if dragging ~= e.name then return end
    f:StopMovingOrSizing()
    dragging = nil
    Drop(e, f)
    Relayout()
end

for _, e in pairs(ENTRIES) do
    local f = getglobal(e.name)
    if f and not e.fixed then
        local entry = e
        f:SetMovable(true)
        f:EnableMouse(true)
        if f.SetClampedToScreen then f:SetClampedToScreen(true) end
        f:RegisterForDrag("LeftButton")
        f:SetScript("OnDragStart", function() StartDrag(entry, this) end)
        f:SetScript("OnDragStop", function() StopDrag(entry, this) end)
    end
end

-- Lista jednotek je prilepena nad spodni listou (Layout.lua): tazeni za ni presouva spodni listu.
local towerBar = getglobal("HeroDefenseTowerBar")
if towerBar and HeroDefenseActionPanel then
    local e = byName.HeroDefenseActionPanel
    towerBar:EnableMouse(true)
    towerBar:RegisterForDrag("LeftButton")
    towerBar:SetScript("OnDragStart", function() StartDrag(e, HeroDefenseActionPanel) end)
    towerBar:SetScript("OnDragStop", function() StopDrag(e, HeroDefenseActionPanel) end)
end


-- Batoh: klient ho pri kazdem otevreni a zavreni tasky znovu ukotvi do praveho dolniho rohu
-- (updateContainerFrameAnchors) a teprve potom okno ukaze. Hned po ukotveni ho rozlozeni vrati na jeho
-- misto, at v rohu ani neproblikne.
if updateContainerFrameAnchors then
    local origAnchors = updateContainerFrameAnchors
    -- Je okno v seznamu otevrenych tasek (ContainerFrame1.bags)? Pri otevirani tam je uz pred zobrazenim.
    local function Listed(name)
        local bags = ContainerFrame1 and ContainerFrame1.bags
        local i = 1
        while bags and bags[i] do
            if bags[i] == name then return true end
            i = i + 1
        end
        return false
    end
    updateContainerFrameAnchors = function()
        local bag = ContainerFrame1
        if dragging or not bag then
            origAnchors()
            return
        end
        -- Klient nastavi jen bod BOTTOMRIGHT a stare body nemaze. S bodem TOPLEFT od rozlozeni by okno
        -- bylo roztazene mezi obema a rozlozeni by z nej zmerilo spatne okraje: batoh by se otevrel
        -- v rohu a na sve misto preskocil az s dalsim prepoctem (changelog 95).
        bag:ClearAllPoints()
        origAnchors()
        -- Oblast podle obsahu hned, ne az po zobrazeni (okno by se pak jeste o par bodu posunulo).
        if bag.hdFit then bag.hdFit() end
        if Listed("ContainerFrame1") then pending = "ContainerFrame1" end
        Relayout()
        pending = nil
    end
end

-- ---- hlidani zmen ---------------------------------------------------------------------------
-- Velikost obrazovky (okno hry, rozliseni, meritko UI), viditelnost a velikost oken: pri zmene
-- se rozlozeni prepocita (okna se objevuji a meni vysku podle stavu hry).

local lastSig, elapsed = nil, 0
local function Signature()
    local W, H = Screen()
    local sig = math.floor(W) .. "x" .. math.floor(H)
    for _, e in pairs(ENTRIES) do
        local f = getglobal(e.name)
        if f then
            local w, h = VisSize(e, f)
            sig = sig .. (f:IsShown() and "|" or "/") .. math.floor(w) .. "," .. math.floor(h)
        end
    end
    return sig
end

-- ---- velikost UI ----------------------------------------------------------------------------
-- Cele UI ve hre (okna Hero Defense i WoW) mensi: meritko UIParent v % puvodniho (HeroDefenseDB.uiScale,
-- vychozi UI_SCALE_PCT). Puvodni meritko se vezme pri prvnim nastaveni, at se zmenseni nenasobi.
-- Karty a nacitaci obrazovku kresli klient (Bevy), ty se nemeni.
local UI_SCALE_PCT = 85
local baseScale = nil

local function ApplyUiScale()
    if not baseScale then baseScale = UIParent:GetScale() or 1 end
    local pct = (HeroDefenseDB and HeroDefenseDB.uiScale) or UI_SCALE_PCT
    local want = baseScale * pct / 100
    if math.abs((UIParent:GetScale() or 1) - want) > 0.001 then
        UIParent:SetScale(want)
    end
end

local watcher = CreateFrame("Frame", "HeroDefenseFramesEvents")
watcher:RegisterEvent("VARIABLES_LOADED")
watcher:RegisterEvent("PLAYER_ENTERING_WORLD")
watcher:SetScript("OnEvent", function()
    ApplyUiScale()
    -- Rozlozeni 4: polohy viditelnych obdelniku (s bannerem); starsi ulozene polohy jednou pryc.
    local db = DB()
    if (db.layout or 1) < LAYOUT_VERSION then
        db.pos = {}
        db.layout = LAYOUT_VERSION
    end
    lastSig = nil
end)
watcher:SetScript("OnUpdate", function()
    elapsed = elapsed + arg1
    if elapsed < 0.1 then return end
    elapsed = 0
    if dragging then return end
    local sig = Signature()
    if sig ~= lastSig then
        lastSig = sig
        Relayout()
    end
end)

SLASH_HERODEFENSEUI1 = "/hdui"
SlashCmdList["HERODEFENSEUI"] = function(msg)
    msg = string.lower(msg or "")
    if msg == "reset" then
        DB().pos = {}
        Relayout()
        DEFAULT_CHAT_FRAME:AddMessage("Argent Stand: rozlozeni oken vraceno na vychozi.")
    elseif string.find(msg, "^scale") then
        local _, _, n = string.find(msg, "^scale%s+(%d+)")
        n = tonumber(n)
        if n and n >= 50 and n <= 150 then
            DB().uiScale = n
            ApplyUiScale()
            DEFAULT_CHAT_FRAME:AddMessage("Argent Stand: velikost UI " .. n .. " %.")
        else
            DEFAULT_CHAT_FRAME:AddMessage("Argent Stand: /hdui scale 50 az 150 (ted " .. (DB().uiScale or UI_SCALE_PCT) .. " %).")
        end
    elseif msg == "lock" then
        local db = DB()
        db.locked = not db.locked
        DEFAULT_CHAT_FRAME:AddMessage("Argent Stand: presouvani oken " .. (db.locked and "zamceno." or "odemceno."))
    else
        DEFAULT_CHAT_FRAME:AddMessage("Argent Stand: okna se presouvaji tazenim. /hdui reset = vychozi rozlozeni, /hdui lock = zamknout, /hdui scale 85 = velikost UI v %.")
    end
end
