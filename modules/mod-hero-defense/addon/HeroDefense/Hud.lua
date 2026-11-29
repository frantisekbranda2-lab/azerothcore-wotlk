-- Hero Defense: dalsi prvky rozhrani hry (vse ve stejnem ramu dialogu jako ostatni okna):
--   - nahled dalsi vlny ve stavebni fazi (zprava W),
--   - vysledkova obrazovka na konci hry (S s fazi E a seznam hracu P),
--   - minimapa aren misto minimapy WoW (zpravy A a M).
-- Zpravy posila server kazdou sekundu (hd_game_client.cpp SendHud).

local WHITE = "Interface\\Buttons\\WHITE8X8"

local function split(s)
    local t = {}
    local start = 1
    while true do
        local i = string.find(s, ";", start, 1)
        if not i then
            table.insert(t, string.sub(s, start))
            return t
        end
        table.insert(t, string.sub(s, start, i - 1))
        start = i + 1
    end
end

local function Panel(name, w, h, strata)
    local f = CreateFrame("Frame", name, UIParent)
    f:SetWidth(w)
    f:SetHeight(h)
    HeroDefense_Skin(f)
    f:SetFrameStrata(strata or "MEDIUM")
    f:Hide()
    return f
end

-- Nadpis na stitku nad horni hranou panelu (Skin.lua).
local function Header(panel, width)
    local t = panel:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    HeroDefense_SkinTitle(panel, t)
    return t
end

local function Text(parent, font, point, rel, relPoint, x, y)
    local t = parent:CreateFontString(nil, "OVERLAY", font)
    t:SetPoint(point, rel, relPoint, x, y)
    return t
end

local function thousands(n)
    local s = tostring(math.floor(n or 0))
    local out = ""
    while string.len(s) > 3 do
        out = " " .. string.sub(s, -3) .. out
        s = string.sub(s, 1, -4)
    end
    return s .. out
end

-- Copper -> "1g 20s 5c" (nulove casti vynecha).
local function money(copper)
    copper = math.floor(copper or 0)
    local g = math.floor(copper / 10000)
    local s = math.floor(math.fmod(copper, 10000) / 100)
    local c = math.fmod(copper, 100)
    local out = ""
    if g > 0 then out = thousands(g) .. "g" end
    if s > 0 then out = out .. (out ~= "" and " " or "") .. s .. "s" end
    if c > 0 or out == "" then out = out .. (out ~= "" and " " or "") .. c .. "c" end
    return out
end

local CLASS_NAMES = { [1] = "Melee", [3] = "Ranged", [7] = "Shaman", [8] = "Spell", [9] = "DoT" }

local state = {
    phase = "L", at = 0, waves = 0, count = 0, myArena = 0,
    roster = {},        -- index -> hrac z P
    arenas = {},        -- index -> { deg, enemies, active, breached }
    me = nil,           -- { fwd, left, facing }
    bossDist = -1,
    shownResult = false,
}

-- ==== 1. nahled dalsi vlny ======================================================================

local wave = Panel("HeroDefenseNextWave", 220, 112)
local WAVE_H, WAVE_H_EXTRA = 112, 140
wave.title = Header(wave, 220)
wave.name = Text(wave, "GameFontHighlight", "TOP", wave, "TOP", 0, -24)
wave.line1 = Text(wave, "GameFontNormalSmall", "TOPLEFT", wave, "TOPLEFT", 20, -44)
wave.line2 = Text(wave, "GameFontNormalSmall", "TOPLEFT", wave.line1, "BOTTOMLEFT", 0, -3)
wave.line3 = Text(wave, "GameFontNormalSmall", "TOPLEFT", wave.line2, "BOTTOMLEFT", 0, -3)
wave.line4 = Text(wave, "GameFontNormalSmall", "TOPLEFT", wave.line3, "BOTTOMLEFT", 0, -3)
-- Skupiny navic a vlastnosti nepratel (assassini, lecitele, regenerace...), az na dva radky.
wave.line5 = Text(wave, "GameFontNormalSmall", "TOPLEFT", wave.line4, "BOTTOMLEFT", 0, -3)
wave.line5:SetWidth(186)
wave.line5:SetJustifyH("LEFT")

-- Pod minimapou aren (vpravo nahore); poloha se da zmenit tazenim (Frames.lua).

local function OnWave(f)
    local n = tonumber(f[2]) or 0
    if n == 0 or state.phase ~= "R" then
        wave:Hide()
        return
    end
    local boss = f[9] == "1"
    wave.title:SetText((boss and "Boss - vlna " or "Dalsi vlna ") .. n)
    wave.name:SetText(f[3] or "?")
    if boss then
        wave.name:SetTextColor(1, 0.25, 0.2)
    else
        wave.name:SetTextColor(1, 1, 1)
    end
    local count, hp = tonumber(f[4]) or 0, tonumber(f[5]) or 0
    local speed, castle, bounty = tonumber(f[6]) or 100, tonumber(f[7]) or 0, tonumber(f[8]) or 0
    -- Odolnost (HERO_DEFENSE_BALANCE.md): fyzicka oranzove, magicka modre; starsi server pole nema.
    local armor, resist = tonumber(f[10]) or 0, tonumber(f[11]) or 0
    wave.line4:SetText("|cffffd100Odolnost|r |cffff9933fyz. " .. armor .. " %|r   |cff66b3ffmag. " .. resist .. " %|r")
    -- 12. pole: skupiny navic a vlastnosti ("2 Gnoll Assassin, regenerace"); starsi server ho nema.
    local extra = f[12] or ""
    if extra ~= "" then
        wave.line5:SetText("|cffff6040Navic|r " .. extra)
        wave:SetHeight(WAVE_H_EXTRA)
    else
        wave.line5:SetText("")
        wave:SetHeight(WAVE_H)
    end
    if boss then
        wave.line1:SetText("|cffffd100Boss|r  HP " .. thousands(hp))
        wave.line3:SetText("|cffffd100Odmena|r " .. money(bounty))
        wave.line2:SetText("|cffffd100Rychlost|r " .. speed .. " %   |cffff4040"
            .. (castle == 0 and "znici hrad" or ("hrad -" .. thousands(castle))) .. "|r")
    else
        wave.line1:SetText("|cffffd100Pocet|r " .. count .. " na arenu   |cffffd100HP|r " .. thousands(hp))
        wave.line2:SetText("|cffffd100Rychlost|r " .. speed .. " %   |cffffd100Hrad|r -" .. thousands(castle) .. " HP")
        wave.line3:SetText("|cffffd100Odmena|r " .. money(bounty) .. " za kus")
    end
    wave:Show()
end

-- ==== 2. vysledkova obrazovka ===================================================================

local COLS = {
    { title = "Hrac",       width = 110, justify = "LEFT" },
    { title = "Class",      width = 56,  justify = "LEFT" },
    { title = "Arena",      width = 40,  justify = "CENTER" },
    { title = "Dmg hrdina", width = 72,  justify = "RIGHT" },
    { title = "Dmg jednotek", width = 72,  justify = "RIGHT" },
    { title = "Zabiti",     width = 50,  justify = "RIGHT" },
    { title = "Pruniky",    width = 52,  justify = "RIGHT" },
    { title = "Ziskano",    width = 74,  justify = "RIGHT" },
}
local ROW = 18
local MAX_ROWS = 8
local tableWidth = 0
for i = 1, table.getn(COLS) do tableWidth = tableWidth + COLS[i].width + 4 end

local results = Panel("HeroDefenseResults", tableWidth + 40, 150, "DIALOG")
results:SetPoint("CENTER", UIParent, "CENTER", 0, 60)
results:EnableMouse(true)
results:SetMovable(true)
results:RegisterForDrag("LeftButton")
results:SetScript("OnDragStart", function() this:StartMoving() end)
results:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
results.title = Header(results, 300)
results.title:SetText("Konec hry")
results.result = Text(results, "GameFontNormalHuge", "TOP", results, "TOP", 0, -26)
results.summary = Text(results, "GameFontHighlight", "TOP", results.result, "BOTTOM", 0, -6)

local x = 20
results.head = {}
for i = 1, table.getn(COLS) do
    local c = COLS[i]
    local t = Text(results, "GameFontNormalSmall", "TOPLEFT", results, "TOPLEFT", x, -84)
    t:SetWidth(c.width)
    t:SetJustifyH(c.justify)
    t:SetText(c.title)
    c.x = x
    x = x + c.width + 4
end
results.rows = {}
for r = 1, MAX_ROWS do
    local row = {}
    for i = 1, table.getn(COLS) do
        local c = COLS[i]
        local t = Text(results, "GameFontHighlightSmall", "TOPLEFT", results, "TOPLEFT", c.x, -84 - r * ROW)
        t:SetWidth(c.width)
        t:SetJustifyH(c.justify)
        row[i] = t
    end
    results.rows[r] = row
end
results.mvp = Text(results, "GameFontNormal", "BOTTOM", results, "BOTTOM", 0, 50)

local resultsClose = CreateFrame("Button", "HeroDefenseResultsClose", results, "UIPanelButtonTemplate")
HeroDefense_StyleButton(resultsClose)
resultsClose:SetPoint("BOTTOM", results, "BOTTOM", 0, 18)
resultsClose:SetText("Zavrit")
resultsClose:SetScript("OnClick", function() results:Hide() end)
local resultsX = CreateFrame("Button", "HeroDefenseResultsX", results, "UIPanelCloseButton")
HeroDefense_SkinClose(resultsX)
resultsX:SetPoint("TOPRIGHT", results, "TOPRIGHT", -6, -6)

local function ResultTitle(result)
    local r = string.lower(result or "")
    if string.find(r, "vyhr") or string.find(r, "win") then
        return "Vitezstvi!", 0.3, 1, 0.3
    elseif string.find(r, "prohr") or string.find(r, "los") then
        return "Porazka", 1, 0.25, 0.2
    end
    return result ~= "" and result or "Hra ukoncena", 1, 0.82, 0
end

local function ShowResults()
    -- Vysledky z konce hry (S;E a za nim P): hned dalsi zprava lobby (S;L, 0 hracu) muze prijit
    -- driv, nez se okno ukaze, proto se ctou z kopie (state.final), ne ze state.roster.
    local final = state.final or { count = state.count, roster = state.roster, waves = state.waves }
    local list = {}
    for i = 1, final.count do
        if final.roster[i] then table.insert(list, final.roster[i]) end
    end
    local text, r, g, b = ResultTitle(state.result)
    results.result:SetText(text)
    results.result:SetTextColor(r, g, b)
    results.summary:SetText("Odehranych vln: " .. final.waves .. "   Hracu: " .. table.getn(list))

    local best, bestScore = nil, -1
    for r = 1, MAX_ROWS do
        local p = list[r]
        local row = results.rows[r]
        for i = 1, table.getn(COLS) do row[i]:SetText("") end
        if p then
            row[1]:SetText(p.name)
            row[2]:SetText(CLASS_NAMES[p.class] or "-")
            row[3]:SetText(p.arena > 0 and p.arena or "-")
            row[4]:SetText(thousands(p.hero))
            row[5]:SetText(thousands(p.tower))
            row[6]:SetText(p.kills)
            row[7]:SetText(p.leaks)
            row[8]:SetText(money(p.earned))
            local score = p.hero + p.tower
            if score > bestScore then best, bestScore = p, score end
        end
    end
    if best and bestScore > 0 then
        results.mvp:SetText("MVP: |cffffffff" .. best.name .. "|r  (" .. thousands(bestScore) .. " poskozeni, "
            .. best.kills .. " zabiti)")
    else
        results.mvp:SetText("")
    end
    results:SetHeight(84 + (table.getn(list) + 1) * ROW + 80)
    results:Show()
end

-- ==== 3. minimapa aren ==========================================================================

local MAP_SIZE = 152
local MAP_YARDS = 215              -- polomer mapy v yardech (zona hry ma 210)
local SCALE = (MAP_SIZE / 2) / MAP_YARDS
local ARENA_DIST = 150             -- stred areny od hradu (areny 100 az 200 yd)

local mm = Panel("HeroDefenseMinimap", MAP_SIZE + 28, MAP_SIZE + 40, "LOW")
mm:SetPoint("TOPRIGHT", UIParent, "TOPRIGHT", -12, -16)     -- jako horni lista (banner 12 px nad ramem)
mm.title = Header(mm, 180)
mm.title:SetText("Areny")
mm:Show()
wave:SetPoint("TOPRIGHT", mm, "BOTTOMRIGHT", 0, -18)

local field = CreateFrame("Frame", "HeroDefenseMinimapField", mm)
field:SetWidth(MAP_SIZE)
field:SetHeight(MAP_SIZE)
field:SetPoint("BOTTOM", mm, "BOTTOM", 0, 14)

local function Rect(parent, w, h, r, g, b, a, layer)
    local t = parent:CreateTexture(nil, layer or "ARTWORK")
    t:SetTexture(WHITE)
    t:SetVertexColor(r, g, b, a or 1)
    t:SetWidth(w)
    t:SetHeight(h)
    return t
end

-- Bod v souradnicich hradu (dopredu = cesta bosse nahoru, doleva = vlevo) na mape.
local function Put(region, fwd, left)
    region:ClearAllPoints()
    region:SetPoint("CENTER", field, "CENTER", -left * SCALE, fwd * SCALE)
end

-- Cesta bosse: pruh od hradu nahoru.
local lane = Rect(field, 6, 250 * SCALE, 0.55, 0.45, 0.3, 0.5, "BORDER")
lane:SetPoint("BOTTOM", field, "CENTER", 0, 0)

local castle = Rect(field, 12, 12, 0.85, 0.75, 0.45, 1, "OVERLAY")
Put(castle, 0, 0)

local arenaMarks = {}
local function ArenaMark(i)
    local m = arenaMarks[i]
    if m then return m end
    m = {}
    m.box = Rect(field, 24, 24, 0.3, 0.3, 0.3, 0.6, "ARTWORK")
    m.num = field:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    m.num:SetPoint("CENTER", m.box, "CENTER", 0, 0)
    m.num:SetText(i)
    m.enemies = field:CreateFontString(nil, "OVERLAY", "GameFontRedSmall")
    m.enemies:SetPoint("TOP", m.box, "BOTTOM", 0, -1)
    arenaMarks[i] = m
    return m
end

local boss = Rect(field, 10, 10, 1, 0.15, 0.1, 1, "OVERLAY")
boss:Hide()

-- Hrac: sipka minimapy WoW natocena podle smeru hrdiny.
local arrow = field:CreateTexture(nil, "OVERLAY")
arrow:SetTexture("Interface\\Minimap\\MinimapArrow")
arrow:SetWidth(24)
arrow:SetHeight(24)
arrow:Hide()

local function Rotate(t, deg)
    local a = math.rad(deg or 0)
    local c, s = math.cos(a), math.sin(a)
    -- uv = stred + otoceni rohu: obraz se otoci proti smeru hodin o deg.
    local function uv(dx, dy) return 0.5 + dx * c - dy * s, 0.5 + dx * s + dy * c end
    local ulx, uly = uv(-0.5, -0.5)
    local llx, lly = uv(-0.5, 0.5)
    local urx, ury = uv(0.5, -0.5)
    local lrx, lry = uv(0.5, 0.5)
    t:SetTexCoord(ulx, uly, llx, lly, urx, ury, lrx, lry)
end

-- Ostatni hrdinove (zprava MO): tecka v barve classy (WoW barvy class), kolem tmavy okraj.
local CLASS_DOT = { [1] = { 0.78, 0.61, 0.43 }, [3] = { 0.67, 0.83, 0.45 }, [7] = { 0.0, 0.44, 0.87 },
                    [8] = { 0.41, 0.8, 0.94 }, [9] = { 0.58, 0.51, 0.79 } }
local otherDots = {}
local function OtherDot(i)
    local d = otherDots[i]
    if d then return d end
    d = {}
    d.edge = Rect(field, 9, 9, 0, 0, 0, 0.9, "OVERLAY")
    d.dot = Rect(field, 7, 7, 1, 1, 1, 1, "OVERLAY")
    otherDots[i] = d
    return d
end

local function UpdateOthers()
    local list = state.others or {}
    for i, o in ipairs(list) do
        local d = OtherDot(i)
        if math.abs(o.fwd) <= MAP_YARDS and math.abs(o.left) <= MAP_YARDS then
            local c = CLASS_DOT[o.class] or { 1, 1, 1 }
            d.dot:SetVertexColor(c[1], c[2], c[3], 1)
            Put(d.edge, o.fwd, o.left)
            Put(d.dot, o.fwd, o.left)
            d.edge:Show()
            d.dot:Show()
        else
            d.edge:Hide()
            d.dot:Hide()
        end
    end
    for i = table.getn(list) + 1, table.getn(otherDots) do
        otherDots[i].edge:Hide()
        otherDots[i].dot:Hide()
    end
end

local function UpdateMap()
    for i, a in pairs(state.arenas) do
        local m = ArenaMark(i)
        local rad = math.rad(a.deg)
        Put(m.box, ARENA_DIST * math.cos(rad), ARENA_DIST * math.sin(rad))
        if a.breached and a.active then
            m.box:SetVertexColor(0.8, 0.1, 0.1, 0.85)
        elseif i == state.myArena then
            m.box:SetVertexColor(0.9, 0.7, 0.1, 0.9)
        elseif a.active then
            m.box:SetVertexColor(0.2, 0.6, 0.2, 0.85)
        else
            m.box:SetVertexColor(0.3, 0.3, 0.3, 0.5)
        end
        m.enemies:SetText(a.enemies > 0 and a.enemies or "")
    end
    if state.bossDist >= 0 then
        Put(boss, math.min(state.bossDist, MAP_YARDS), 0)
        boss:Show()
    else
        boss:Hide()
    end
    local me = state.me
    if me and math.abs(me.fwd) <= MAP_YARDS and math.abs(me.left) <= MAP_YARDS then
        Put(arrow, me.fwd, me.left)
        Rotate(arrow, me.facing)
        arrow:Show()
    else
        arrow:Hide()
    end
end

-- Tooltip: legenda.
mm:EnableMouse(true)
mm:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_LEFT")
    GameTooltip:AddLine("Areny")
    GameTooltip:AddLine("Nahore cesta bosse, uprostred hrad.", 1, 1, 1)
    GameTooltip:AddLine("Zluta: tvoje arena, zelena: hraje se, seda: volna.", 1, 1, 1)
    GameTooltip:AddLine("Cervena: nepritel prosel (bez truhly).", 1, 1, 1)
    GameTooltip:AddLine("Cislo pod arenou: nepratel v ni.", 1, 1, 1)
    GameTooltip:AddLine("Sipka: ty. Tecky: ostatni hrdinove (barva podle classy).", 1, 1, 1)
    GameTooltip:Show()
end)
mm:SetScript("OnLeave", function() GameTooltip:Hide() end)

-- ==== zpravy ====================================================================================

local events = CreateFrame("Frame", "HeroDefenseHudEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 then
        return
    end
    local f = split(arg2)
    local kind = f[1]
    if kind == "S" then
        state.phase = f[2]
        state.waves = tonumber(f[3]) or 0
        state.count = tonumber(f[10]) or 0
        state.myArena = tonumber(f[11]) or 0
        state.at = GetTime()
        if state.phase == "E" then
            -- Seznam hracu (P) prijde hned za S: okno az po nem. Kopie pro vysledkove okno.
            if not state.shownResult then
                state.result = f[12] or ""
                state.resultAt = GetTime() + 0.3
                state.shownResult = true
                state.final = { count = state.count, roster = {}, waves = state.waves }
                state.collectFinal = true
            end
        else
            state.shownResult = false
            state.collectFinal = false
            -- Nova hra: vysledky minule hry pryc. V lobby zustanou, ve hre by az do kliknuti
            -- zakryvaly obrazovku (backlog 10).
            if state.phase == "R" and results:IsShown() then
                results:Hide()
            end
        end
        if state.phase ~= "R" then wave:Hide() end
    elseif kind == "P" then
        local i = tonumber(f[2])
        if i then
            state.roster[i] = {
                name = f[3] or "?", arena = tonumber(f[4]) or 0, hero = tonumber(f[5]) or 0,
                tower = tonumber(f[6]) or 0, earned = tonumber(f[7]) or 0, kills = tonumber(f[10]) or 0,
                leaks = tonumber(f[11]) or 0, class = tonumber(f[13]) or 0,
            }
            if state.collectFinal and state.final then
                state.final.roster[i] = state.roster[i]
            end
        end
    elseif kind == "W" then
        OnWave(f)
    elseif kind == "A" then
        local i = tonumber(f[2])
        if i then
            state.arenas[i] = { deg = tonumber(f[3]) or 0, enemies = tonumber(f[4]) or 0,
                                active = f[5] == "1", breached = f[6] == "1" }
        end
    elseif kind == "M" then
        state.me = { fwd = tonumber(f[2]) or 0, left = tonumber(f[3]) or 0, facing = tonumber(f[4]) or 0 }
        state.bossDist = tonumber(f[5]) or -1
        UpdateMap()
    elseif kind == "MO" then
        state.others = {}
        for k = 2, table.getn(f) do
            local _, _, fw, le, cl = string.find(f[k] or "", "^(%-?%d+),(%-?%d+),(%d+)$")
            if fw then
                table.insert(state.others, { fwd = tonumber(fw), left = tonumber(le), class = tonumber(cl) })
            end
        end
        UpdateOthers()
    end
end)

-- Hra nemoc z oziveni nedava (server, hd_core_bridge.cpp): potvrzeni oziveni u Spirit Healera ji nema
-- hlasit. UIParent pak ukaze okno bez nemoci (XP_LOSS_NO_SICKNESS...), kdyz tahle funkce vrati nil.
GetResSicknessDuration = function() return nil end

local elapsed = 0
events:SetScript("OnUpdate", function()
    -- Padly hrdina ve hre se jako duch neuvolni (ozije na konci kola ve sve arene, server
    -- HeroDefense_BlockRepop): okno "Release Spirit" pryc.
    if state.phase == "R" and StaticPopup_Visible and StaticPopup_Visible("DEATH") then
        StaticPopup_Hide("DEATH")
    end
    if state.resultAt and GetTime() >= state.resultAt then
        state.resultAt = nil
        ShowResults()
    end
    elapsed = elapsed + (arg1 or 0)
    if elapsed < 0.5 then return end
    elapsed = 0
    -- Zpravy prestaly chodit (hrac odesel od hradu): nahled vlny a hrac na mape pryc.
    if GetTime() - state.at > 3 then
        wave:Hide()
        arrow:Hide()
        state.others = {}
        UpdateOthers()
    end
end)

-- Ladeni: /hdres ukaze posledni vysledkovou obrazovku.
SLASH_HERODEFENSERESULTS1 = "/hdres"
SlashCmdList["HERODEFENSERESULTS"] = function() ShowResults() end
