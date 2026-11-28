-- Hero Defense: zvuky na pokyn serveru. Zprava SND;jmeno zahraje Sounds\jmeno.wav z teto slozky
-- (jen pismena a cislice, at zprava nemuze ukazat jinam). Soubory jsou WAV: klient 1.12 ani Benilla
-- OGG neprehraji.
--   SND;Cheer     hraci padla korist z nepritele (HdGame::RollLoot)
--   SND;Illidan   zacala hra, vsem hracum (HdGame::StartGame)
--   SND;Chicken   nekdo napsal do chatu "chicken", vsem hracum (HdChat, hero_defense.cpp)
-- /hdsound jmeno zahraje zvuk na zkousku.

local DIR = "Interface\\AddOns\\HeroDefense\\Sounds\\"

local function Play(name)
    if name and string.find(name, "^%w+$") then
        PlaySoundFile(DIR .. name .. ".wav")
    end
end

local events = CreateFrame("Frame")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 4) ~= "SND;" then return end
    Play(string.sub(arg2, 5))
end)

SLASH_HDSOUND1 = "/hdsound"
SlashCmdList["HDSOUND"] = function(msg)
    Play(msg ~= "" and msg or "Cheer")
end
