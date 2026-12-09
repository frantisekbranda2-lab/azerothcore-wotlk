-- Hero Defense: tank na zavodisti v lobby (server hd_raceway.cpp, changelog 51 a 52).
--
-- Tank je vozidlo WoW: nastupuje se pravym kliknutim, ridi klavesami pohybu. Jeho kouzla jsou
-- v bezne spodni liste na mistech 1 az 3 (zrychleni, strela, vystoupit), stejne jako postoje
-- valecnika: WoW pro ne ma druhou sadu tlacitek (BonusActionButton, strana akci 11) a Layout.lua
-- ji drzi na miste tlacitek kouzel hrdiny.
--
-- WoW by jinak po nastupu spodni listu vymenil za listu vozidel (VehicleMenuBar). Ta do rozhrani
-- hry nepatri a prekryvala by okno lobby, proto se vymena vypina. Hra jina vozidla nema.

function MainMenuBar_ToVehicleArt()
end

-- Pojistka: kdyby listu vozidel ukazal jiny kod, schovat ji a vratit spodni listu.
local events = CreateFrame("Frame", "HeroDefenseTankEvents")
local tick = 0
events:SetScript("OnUpdate", function()
    tick = tick + arg1
    if tick < 0.5 then return end
    tick = 0
    if not UnitInVehicle("player") then return end
    if VehicleMenuBar and VehicleMenuBar:IsShown() then
        VehicleMenuBar:Hide()
    end
    if MainMenuBar and not MainMenuBar:IsShown() then
        MainMenuBar:Show()
    end
end)
