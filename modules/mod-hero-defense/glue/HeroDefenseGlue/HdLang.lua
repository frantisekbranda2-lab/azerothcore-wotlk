-- KOPIE addon/HeroDefense/Lang.lua (python tools/preklad/sestav.py). Upravovat tam.
-- Argent Stand: jazyk hry. Zdrojove texty jsou cesky (addon, menu, server, data); tento soubor je za behu
-- preklada do zvoleneho jazyka. Stejny soubor nacita addon ve hre i menu (glue/HeroDefenseGlue/HdLang.lua
-- je jeho kopie, stejne jako slovnik LangEN.lua / HdLangEN.lua) - pri zmene upravit obe.
--
-- Jak to funguje:
--   * Slovnik HeroDefense_LangEN: cesky kousek textu -> anglicky. Kousek = text mezi cisly, barvami
--     (|cff..), odkazy a konci radku, takze "Vlna 5 z 20" jsou kousky "Vlna" a "z".
--   * Translate(text): cely text ve slovniku, jinak se rozdeli na kousky; kousek, ktery ve slovniku neni
--     (jsou v nem dosazena jmena), se projde zleva a nahrazuji se nejdelsi zname fraze.
--   * Preklad se dela pri kresleni: SetText napisu a tlacitek, radky tooltipu a zpravy hry v chatu jdou
--     pres Translate (obaleni metod ve spolecne tabulce metod widgetu). Kod addonu dal pracuje s ceskymi
--     texty: GetText vraci puvodni text.
--   * Jazyk je v CVaru hdLanguage ("cs" / "en"). Po prepnuti se vsechny uz nastavene napisy prepisou.
--
-- Verejne: HeroDefense_Lang.Get(), .Set(kod), .Toggle(), .Name(kod), .OnChange(fn), HD_T(text).

local D = HeroDefense_LangEN or {};
local L = { codes = { "cs", "en" }, missing = {} };
HeroDefense_Lang = L;

local lang = "cs";
local LET = "[%a\128-\255]";
local sub, find, match, byte, len = string.sub, string.find, string.match, string.byte, string.len;

local function CVarGet(name)
    local get = HeroDefense_GetCVar or GetCVar;
    if ( not get ) then return nil; end
    local ok, v = pcall(get, name);
    if ( ok ) then return v; end
    return nil;
end

local function CVarSet(name, value)
    local set = HeroDefense_SetCVar or SetCVar;
    if ( set ) then pcall(set, name, value); end
end

-- ---- slovnik: hledani frazi podle prvniho slova ------------------------------------------------

local index = {};
for k, v in pairs(D) do
    if ( k ~= v ) then
        local tok = match(k, "^" .. LET .. "+") or sub(k, 1, 1);
        -- Kratka samostatna slova ("a", "do", "na") jen jako cely kousek, ne uvnitr cizi vety.
        if ( tok ~= k or len(k) >= 4 ) then
            local list = index[tok];
            if ( not list ) then list = {}; index[tok] = list; end
            table.insert(list, k);
        end
    end
end
for _, list in pairs(index) do
    table.sort(list, function(a, b) return len(a) > len(b); end);
end

local chunkCache, textCache, cached = {}, {}, 0;

local function Greedy(core)
    local i, n, parts, changed = 1, len(core), {}, false;
    while ( i <= n ) do
        local ch = sub(core, i, i);
        local tok = ch;
        if ( find(ch, LET) ) then tok = match(core, "^" .. LET .. "+", i) or ch; end
        local done = false;
        local list = ( ch ~= " " ) and index[tok];
        if ( list ) then
            for _, k in ipairs(list) do
                local kl = len(k);
                if ( sub(core, i, i + kl - 1) == k ) then
                    local nx = sub(core, i + kl, i + kl);
                    if ( nx == "" or not find(nx, LET) or not find(sub(k, -1), LET) ) then
                        parts[#parts + 1] = D[k];
                        i = i + kl;
                        done, changed = true, true;
                        break;
                    end
                end
            end
        end
        if ( not done ) then
            parts[#parts + 1] = tok;
            i = i + len(tok);
        end
    end
    if ( not changed ) then return core; end
    return table.concat(parts);
end

local function Chunk(c)
    local hit = chunkCache[c];
    if ( hit ) then return hit; end
    local lead, core, trail = match(c, "^(%s*)(.-)(%s*)$");
    local out = c;
    if ( core and core ~= "" and find(core, LET) ) then
        local e = D[core];
        if ( e ) then
            out = lead .. e .. trail;
        else
            local g = Greedy(core);
            -- Pro hledani chybejicich prekladu (L.track = true, vypis L.missing).
            if ( L.track and g == core ) then L.missing[core] = true; end
            out = lead .. g .. trail;
        end
    end
    chunkCache[c] = out;
    return out;
end

-- Delka pevne casti textu (cislo, barva, odkaz, konec radku) na pozici pos, nebo nil.
local function Hard(s, pos, b)
    if ( b == 124 ) then                                   -- |
        local nx = sub(s, pos + 1, pos + 1);
        if ( nx == "c" ) then return 10; end
        if ( nx == "r" or nx == "h" ) then return 2; end
        if ( nx == "T" ) then local _, e = find(s, "|t", pos + 2, true); return e and ( e - pos + 1 ) or nil; end
        if ( nx == "H" ) then local _, e = find(s, "|h", pos + 2, true); return e and ( e - pos + 1 ) or nil; end
        return nil;
    end
    if ( b >= 48 and b <= 57 ) then                        -- cislo vcetne desetinne casti
        local e = match(s, "^%d+()", pos);
        while ( true ) do
            local e2 = match(s, "^[%.,]%d+()", e);
            if ( not e2 ) then break; end
            e = e2;
        end
        return e - pos;
    end
    if ( b == 10 or b == 9 or b == 34 or b == 94 ) then return 1; end      -- \n \t " ^
    if ( b == 62 and byte(s, pos + 1) == 62 ) then return 2; end           -- >>
    if ( b == 123 ) then                                   -- {...}
        local e = match(s, "^{[^{}]*}()", pos);
        return e and ( e - pos ) or nil;
    end
    return nil;
end

local function Translate(s)
    if ( lang == "cs" or type(s) ~= "string" or s == "" ) then return s; end
    local hit = textCache[s];
    if ( hit ) then return hit; end
    local out = D[s];
    if ( not out ) then
        if ( not find(s, LET) ) then
            out = s;
        else
            local parts, pos, start, n = {}, 1, 1, len(s);
            while ( pos <= n ) do
                local tl = Hard(s, pos, byte(s, pos));
                if ( tl and tl > 0 ) then
                    if ( pos > start ) then parts[#parts + 1] = Chunk(sub(s, start, pos - 1)); end
                    parts[#parts + 1] = sub(s, pos, pos + tl - 1);
                    pos = pos + tl;
                    start = pos;
                else
                    pos = pos + 1;
                end
            end
            if ( start <= n ) then parts[#parts + 1] = Chunk(sub(s, start, n)); end
            out = table.concat(parts);
        end
    end
    -- Texty s menicim se obsahem (odpocty jsou rozdelene na kousky, ale jmena ne): zasoba se obcas vysype.
    cached = cached + 1;
    if ( cached > 4000 ) then textCache, cached = {}, 0; end
    textCache[s] = out;
    return out;
end

HD_T = Translate;

-- ---- encyklopedie: odstavce zalomene serverem ----------------------------------------------------

-- Server posila text detailu encyklopedie uz zalomeny po radcich (hd_wiki.cpp, wrap znaku), takze vety
-- jsou rozdelene mezi radky. V jinem jazyce se radky odstavce nejdriv spoji, prelozi a zalomi znovu.
-- d = detail polozky s polem d.lines ({ style = "t", text = ... }); vraci radky ke kresleni.
function L.Paragraphs(d, wrap)
    if ( lang == "cs" ) then return d.lines; end
    if ( d.hdLang == lang and d.hdLines ) then return d.hdLines; end
    local lines, out = d.lines, {};
    local i, n = 1, #lines;
    while ( i <= n ) do
        local l = lines[i];
        if ( l.style == "t" and not l.link ) then
            local text = l.text;
            while ( i < n ) do
                local nx = lines[i + 1];
                if ( nx.style ~= "t" or nx.link ) then break; end
                -- Prvni slovo dalsiho radku by se na tento radek veslo: dalsi radek je novy odstavec.
                local word = match(nx.text, "^%S+") or "";
                if ( len(lines[i].text) + 1 + len(word) <= wrap ) then break; end
                text = text .. " " .. nx.text;
                i = i + 1;
            end
            text = Translate(text);
            local at, tl = 1, len(text);
            while ( at <= tl ) do
                while ( at <= tl and byte(text, at) == 32 ) do at = at + 1; end
                if ( at > tl ) then break; end
                local e = math.min(tl, at + wrap - 1);
                if ( e < tl ) then
                    for k = e + 1, at + 1, -1 do
                        if ( byte(text, k) == 32 ) then e = k - 1; break; end
                    end
                end
                out[#out + 1] = { style = "t", text = sub(text, at, e) };
                at = e + 1;
            end
        else
            out[#out + 1] = l;
        end
        i = i + 1;
    end
    d.hdLang, d.hdLines = lang, out;
    return out;
end

-- ---- napisy a tlacitka: SetText / GetText ---------------------------------------------------------

local original = setmetatable({}, { __mode = "k" });   -- widget -> cesky text
local applied = setmetatable({}, { __mode = "k" });    -- widget -> text, ktery jsme nastavili
local rawSet, rawGet = {}, {};                         -- tabulka metod -> puvodni SetText / GetText

local function Methods(obj)
    local mt = obj and getmetatable(obj);
    local idx = mt and mt.__index;
    if ( type(idx) == "table" ) then return idx; end
    return nil;
end

local function HookText(obj)
    local idx = Methods(obj);
    if ( not idx or rawSet[idx] or type(idx.SetText) ~= "function" ) then return; end
    local set, setf, get = idx.SetText, idx.SetFormattedText, idx.GetText;
    rawSet[idx], rawGet[idx] = set, get;
    idx.SetText = function(self, text, ...)
        if ( type(text) == "string" ) then
            original[self] = text;
            if ( lang ~= "cs" ) then text = Translate(text); end
            applied[self] = text;
        else
            original[self], applied[self] = nil, nil;
        end
        return set(self, text, ...);
    end;
    if ( type(setf) == "function" ) then
        idx.SetFormattedText = function(self, fmt, ...)
            local ok, text = pcall(string.format, fmt, ...);
            if ( ok ) then return idx.SetText(self, text); end
            return setf(self, fmt, ...);
        end;
    end
    if ( type(get) == "function" ) then
        idx.GetText = function(self)
            local cur = get(self);
            if ( lang ~= "cs" ) then
                local o = original[self];
                if ( o and cur == applied[self] ) then return o; end
            end
            return cur;
        end;
    end
end

local function Refresh()
    for obj, text in pairs(original) do
        local idx = Methods(obj);
        local set, get = idx and rawSet[idx], idx and rawGet[idx];
        if ( set ) then
            -- Jen napis, ktery od naseho SetText nikdo nezmenil jinou cestou.
            local ok, cur = pcall(get or function() return applied[obj]; end, obj);
            if ( ok and cur == applied[obj] ) then
                local new = Translate(text);
                applied[obj] = new;
                pcall(set, obj, new);
            end
        end
    end
end

-- ---- tooltipy -----------------------------------------------------------------------------------

local tipHooked = {};

local function HookTip(tip)
    local idx = Methods(tip);
    if ( not idx or tipHooked[idx] ) then return; end
    tipHooked[idx] = true;
    local set, add, add2 = idx.SetText, idx.AddLine, idx.AddDoubleLine;
    if ( type(set) == "function" ) then
        idx.SetText = function(self, text, ...) return set(self, Translate(text), ...); end;
    end
    if ( type(add) == "function" ) then
        idx.AddLine = function(self, text, ...) return add(self, Translate(text), ...); end;
    end
    if ( type(add2) == "function" ) then
        idx.AddDoubleLine = function(self, left, right, ...) return add2(self, Translate(left), Translate(right), ...); end;
    end
end

-- Radky, ktere do tooltipu napsal klient sam (predmet, kouzlo, jednotka).
local function TipLines(tip)
    if ( lang == "cs" or not tip or not tip.GetName or not tip.NumLines ) then return; end
    local name = tip:GetName();
    if ( not name ) then return; end
    for i = 1, tip:NumLines() do
        for _, side in pairs({ "TextLeft", "TextRight" }) do
            local fs = getglobal(name .. side .. i);
            local idx = fs and Methods(fs);
            local get, set = idx and rawGet[idx], idx and rawSet[idx];
            if ( get and set ) then
                local text = get(fs);
                local new = Translate(text);
                if ( new ~= text ) then set(fs, new); end
            end
        end
    end
end

local function HookTipScripts(tip)
    if ( not tip or not tip.HookScript or tip.hdLang ) then return; end
    tip.hdLang = true;
    for _, script in pairs({ "OnTooltipSetItem", "OnTooltipSetSpell", "OnTooltipSetUnit" }) do
        pcall(tip.HookScript, tip, script, TipLines);
    end
end

-- ---- chat a hlasky --------------------------------------------------------------------------------

local playerChat = false;

local function HookMessages(frame)
    local idx = Methods(frame);
    if ( not idx or tipHooked[idx] or type(idx.AddMessage) ~= "function" ) then return; end
    tipHooked[idx] = true;
    local add = idx.AddMessage;
    idx.AddMessage = function(self, text, ...)
        if ( not playerChat ) then text = Translate(text); end
        return add(self, text, ...);
    end;
end

-- Zpravy hracu se neprekladaji, jen zpravy hry (system, hlasky jednotek) a vypisy addonu.
local GAME_CHAT = { CHAT_MSG_SYSTEM = true, CHAT_MSG_MONSTER_SAY = true, CHAT_MSG_MONSTER_YELL = true,
    CHAT_MSG_MONSTER_EMOTE = true, CHAT_MSG_MONSTER_WHISPER = true, CHAT_MSG_RAID_BOSS_EMOTE = true,
    CHAT_MSG_RAID_BOSS_WHISPER = true, CHAT_MSG_LOOT = true, CHAT_MSG_MONEY = true };

if ( type(ChatFrame_MessageEventHandler) == "function" ) then
    local handler = ChatFrame_MessageEventHandler;
    ChatFrame_MessageEventHandler = function(self, event, ...)
        local was = playerChat;
        playerChat = ( type(event) == "string" and sub(event, 1, 9) == "CHAT_MSG_" and not GAME_CHAT[event] );
        local ok, a, b = pcall(handler, self, event, ...);
        playerChat = was;
        if ( not ok ) then error(a, 0); end
        return a, b;
    end;
end

-- ---- zapojeni -------------------------------------------------------------------------------------

do
    local host = CreateFrame("Frame");
    HookText(host:CreateFontString());
    for _, kind in pairs({ "Button", "CheckButton" }) do
        local ok, w = pcall(CreateFrame, kind);
        if ( ok and w ) then
            HookText(w);
            if ( w.Hide ) then w:Hide(); end
        end
    end
    for _, name in pairs({ "GameTooltip", "ItemRefTooltip", "ShoppingTooltip1", "ShoppingTooltip2", "GlueTooltip" }) do
        local tip = getglobal(name);
        if ( tip ) then HookTip(tip); HookTipScripts(tip); end
    end
    for _, name in pairs({ "ChatFrame1", "UIErrorsFrame" }) do
        local f = getglobal(name);
        if ( f ) then HookMessages(f); end
    end
end

-- ---- jazyk ------------------------------------------------------------------------------------------

local NAMES = { cs = "Cestina", en = "English" };
local listeners = {};

function L.Get() return lang; end
function L.Name(code) return NAMES[code or lang] or code; end
function L.OnChange(fn) table.insert(listeners, fn); end

-- Popisek tlacitka pro prepnuti v prave zvolenem jazyce.
function L.Label()
    if ( lang == "en" ) then return "Language: English"; end
    return "Jazyk: Cestina";
end

function L.Set(code, quiet)
    if ( not NAMES[code] ) then code = "cs"; end
    if ( code == lang ) then return; end
    lang = code;
    chunkCache, textCache, cached = {}, {}, 0;
    if ( not quiet ) then CVarSet("hdLanguage", code); end
    Refresh();
    for _, fn in pairs(listeners) do pcall(fn, code); end
end

function L.Toggle()
    if ( lang == "cs" ) then L.Set("en"); else L.Set("cs"); end
end

L.Set(CVarGet("hdLanguage") or "cs", true);
