-- Hero Defense: popisek predmetu z odkazu ukaze vsechny modifikatory kusu.
--
-- Odkaz predmetu (item:id:enchant:drahokam1:drahokam2:drahokam3:...) nese jen enchanty slotu 0 a 2
-- az 4, tedy uroven kusu a nejvys tri modifikatory. Treti a ctvrty modifikator sedi ve slotech 5 a 6
-- a do odkazu se nedostanou. Server proto ke kusu posle cely seznam (HdItems::LinkInfo):
--   IL;id:s0:s2:s3:s4;id,id...    kus, ktery nekdo poslal odkazem do chatu (HdItems::ShareLinks)
-- Klic je zacatek odkazu (id predmetu a ctyri enchanty), id enchantu jako v Loot.lua (39000 + uroven,
-- 40000 + typ x 1000 + hodnota, texty v ItemAffixes.lua). Popisek z odkazu (klik na odkaz v chatu,
-- spolecna banka v Bank.lua) pak dostane radky, ktere v nem chybi.

local known = {}        -- "id:s0:s2:s3:s4" -> { id enchantu, ... }
local count = 0
local MAX_KNOWN = 400   -- pak se seznam zahodi (stare odkazy v chatu ukazou jen to, co nesou)

-- Zapamatuje si modifikatory kusu: info = "id:s0:s2:s3:s4;id,id...". Vrati klic a seznam id.
function HeroDefense_LinkInfo(info)
    local _, _, key, list = string.find(info or "", "^(%d+:%d+:%d+:%d+:%d+);([%d,]*)$")
    if not key then
        return nil
    end
    local ids = {}
    for id in string.gmatch(list, "(%d+)") do
        table.insert(ids, tonumber(id))
    end
    if not known[key] then
        count = count + 1
        if count > MAX_KNOWN then
            known = {}
            count = 1
        end
    end
    known[key] = ids
    return key, ids
end

-- Text a barva radku modifikatoru, jak ho pise klient u kusu v batohu.
local function Line(id)
    if id >= HD_ENCHANT_AFFIX then
        local kind = math.floor((id - HD_ENCHANT_AFFIX) / 1000)
        local text = HD_AFFIX_TEXTS[kind]
        if text then
            local value = id - HD_ENCHANT_AFFIX - kind * 1000
            return (string.gsub(text, "%%d", tostring(value))), 0, 1, 0
        end
    elseif id > HD_ENCHANT_TIER then
        return "Uroven predmetu " .. (id - HD_ENCHANT_TIER), 0, 0.44, 0.87
    end
end

-- Ma uz popisek presne tenhle radek? (Ne jen jako cast jineho: "+5 Zivoty" a "+5 Zivoty za 5 s".)
local function Has(tip, text)
    local name = tip:GetName()
    if not name then
        return false
    end
    for i = 1, tip:NumLines() do
        local line = getglobal(name .. "TextLeft" .. i)
        if line and line:GetText() == text then
            return true
        end
    end
    return false
end

-- Doplni do popisku radky modifikatoru, ktere v nem jeste nejsou (ty, ktere nese odkaz, uz napsal
-- klient). Vrati, jestli neco pridal.
local function Fill(tip, link)
    local _, _, key = string.find(link or "", "item:(%d+:%d+:%d+:%d+:%d+)")
    local ids = key and known[key]
    if not ids then
        return false
    end
    local added = false
    for i = 1, table.getn(ids) do
        local text, r, g, b = Line(ids[i])
        if text and not Has(tip, text) then
            tip:AddLine(text, r, g, b)
            added = true
        end
    end
    return added
end

-- Popisek z odkazu: hned po SetHyperlink, a znovu pokazde, kdyz ho klient postavi sam (data predmetu
-- dorazila ze serveru az po kliknuti; OnTooltipSetItem bezi pred zobrazenim, Show tam neni treba).
local function Hook(tip)
    local orig = tip and tip.SetHyperlink
    if not orig then
        return
    end
    tip.SetHyperlink = function(self, link, a2, a3)
        local r1, r2, r3 = orig(self, link, a2, a3)
        -- Druhy klik na stejny odkaz v chatu popisek zavira: schovany se nedoplnuje ani neukazuje.
        if self:IsShown() and Fill(self, link) then
            self:Show()
        end
        return r1, r2, r3
    end
    tip:HookScript("OnTooltipSetItem", function(self)
        local _, link = self:GetItem()
        Fill(self, link)
    end)
end
Hook(ItemRefTooltip)
Hook(GameTooltip)

local events = CreateFrame("Frame")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 == "HD" and arg2 and string.sub(arg2, 1, 3) == "IL;" then
        HeroDefense_LinkInfo(string.sub(arg2, 4))
    end
end)
