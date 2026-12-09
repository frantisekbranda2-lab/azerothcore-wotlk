-- Hero Defense: tank na zavodisti v lobby (server hd_raceway.cpp, changelog 51).
--
-- Tank je vozidlo WoW: nastupuje se pravym kliknutim, ridi klavesami pohybu. Dokud v nem hrac
-- sedi, je nad spodni listou panel se dvema tlacitky: "Vpred" pusti prvni kouzlo vozidla
-- (zrychleni na par sekund) a "Vystoupit" z tanku vystoupi. Lista vozidel WoW se neukazuje:
-- prekryvala by okno lobby. Spodni lista hrdiny je po dobu jizdy schovana (to dela WoW sam),
-- panel proto stoji na jejim miste.

-- Prvni kouzlo vozidla je v liste akci na slotu 121 (lista vozidla, strana 11).
local BOOST_SLOT = 121

local panel = CreateFrame("Frame", "HeroDefenseTank", UIParent)
panel:SetWidth(250)
panel:SetHeight(62)
panel:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 22)
panel:SetFrameStrata("LOW")
HeroDefense_Skin(panel)
panel:Hide()

local title = panel:CreateFontString(nil, "OVERLAY", "GameFontNormal")
title:SetText("Tank")
HeroDefense_SkinTitle(panel, title)

local function Boost()
    if HasAction(BOOST_SLOT) then
        UseAction(BOOST_SLOT)
    end
end

local boost = CreateFrame("Button", "HeroDefenseTankBoost", panel, "UIPanelButtonTemplate")
HeroDefense_StyleButton(boost, 104)
boost:SetPoint("LEFT", panel, "LEFT", 16, -4)
boost:SetText("Vpred")
boost:SetScript("OnClick", Boost)
boost:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_TOP")
    GameTooltip:SetText("Vpred")
    GameTooltip:AddLine("Na 5 sekund zrychli tank na dvojnasobek.", 1, 0.82, 0, 1)
    GameTooltip:Show()
end)
boost:SetScript("OnLeave", function() GameTooltip:Hide() end)

local leave = CreateFrame("Button", "HeroDefenseTankLeave", panel, "UIPanelButtonTemplate")
HeroDefense_StyleButton(leave, 104)
leave:SetPoint("RIGHT", panel, "RIGHT", -16, -4)
leave:SetText("Vystoupit")
leave:SetScript("OnClick", function() VehicleExit() end)

local function Refresh()
    if UnitInVehicle("player") then
        panel:Show()
        if VehicleMenuBar and VehicleMenuBar:IsShown() then
            VehicleMenuBar:Hide()
        end
    else
        panel:Hide()
    end
end

local events = CreateFrame("Frame", "HeroDefenseTankEvents")
events:RegisterEvent("UNIT_ENTERED_VEHICLE")
events:RegisterEvent("UNIT_EXITED_VEHICLE")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:SetScript("OnEvent", Refresh)
-- Pojistka: udalost muze prijit driv, nez klient o vozidle vi.
local tick = 0
events:SetScript("OnUpdate", function()
    tick = tick + arg1
    if tick < 0.5 then return end
    tick = 0
    Refresh()
end)

function HeroDefense_TankBoost()
    Boost()
end
