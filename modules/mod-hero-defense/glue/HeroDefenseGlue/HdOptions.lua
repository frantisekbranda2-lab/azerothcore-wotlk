-- Argent Stand: okna menu, ktera kresli puvodni GlueXML (nastaveni grafiky a zvuku, jeho rozcestnik,
-- hlasky a potvrzeni GlueDialog, rozbalovaci nabidky), ve vzhledu nasich panelu: tmavy podklad
-- s matne zlatym ramem, nase tlacitka (HdCommon.lua) a ovladaci prvky (HdControls.lua). Logika oken
-- zustava puvodni, meni se jen kresba.
--
-- Okna se projdou hned pri nacteni a pak, dokud jsou videt (petkrat za vterinu): cast prvku vznika az po otevreni.
-- Hotove prvky se preskakuji.

local WINDOWS = {
    "OptionsSelectFrame", "VideoOptionsFrame", "AudioOptionsFrame", "GlueDialog", "GlueDialogBackground",
    "GlueDropDownList1", "GlueDropDownList2", "DropDownList1", "DropDownList2",
    "ServerAlertFrame", "ConnectionHelpFrame", "CharacterRenameDialog",
};

local PANEL_BG = { 0.045, 0.04, 0.035, 0.96 };
local BOX_BG = { 0.03, 0.028, 0.025, 0.9 };

local function Path(t)
    local p = t and t.GetTexture and t:GetTexture();
    if ( type(p) == "string" ) then return p; end
    return "";
end

-- Ram okna nebo vnitrniho ramecku z WoW (dialog, tooltip) -> nas plochy panel.
local function Panel(f, inner)
    local bd = f.GetBackdrop and f:GetBackdrop();
    if ( type(bd) ~= "table" or not bd.edgeFile or bd.edgeFile == HDG.WHITE ) then return; end
    f:SetBackdrop(HDG.SLOT_BACKDROP);
    local bg = inner and BOX_BG or PANEL_BG;
    f:SetBackdropColor(bg[1], bg[2], bg[3], bg[4]);
    f:SetBackdropBorderColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.9);
end

-- Obrazky WoW na ramci: zahlavi dialogu, ram tooltipu slozeny z textur, podklad dialogu.
local function HideArt(f)
    local regions = { f:GetRegions() };
    for _, r in pairs(regions) do
        if ( r:GetObjectType() == "Texture" and not r.hdArt ) then
            local p = Path(r);
            if ( string.find(p, "DialogBox") or string.find(p, "Tooltip%-Border") or string.find(p, "Tooltip%-Background") ) then
                r.hdArt = true;
                r:SetAlpha(0);
            end
        end
    end
end

-- Ma ramec ram tooltipu slozeny z vlastnich textur (seznam kategorii nastaveni)?
local function TextureRing(f)
    local regions = { f:GetRegions() };
    for _, r in pairs(regions) do
        if ( r:GetObjectType() == "Texture" and string.find(Path(r), "Tooltip%-Border") ) then return true; end
    end
    return false;
end

-- Okna, kde tlacitka WoW lezi tesne u sebe (jejich obrazek mel okraj uvnitr): nase se o kus zmensi.
local TIGHT = { OptionsSelectFrame = true, VideoOptionsFrame = true, AudioOptionsFrame = true };

local function Sweep(f, depth, tight)
    if ( not f.hdSwept ) then
        f.hdSwept = true;
        if ( depth > 0 and not ( f.GetBackdrop and f:GetBackdrop() ) and TextureRing(f) ) then
            HideArt(f);
            f:SetBackdrop(HDG.SLOT_BACKDROP);
            f:SetBackdropColor(BOX_BG[1], BOX_BG[2], BOX_BG[3], BOX_BG[4]);
            f:SetBackdropBorderColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.9);
        else
            Panel(f, depth > 0);
            HideArt(f);
        end
        if ( f:GetObjectType() == "Button" ) then
            local p = Path(f.GetNormalTexture and f:GetNormalTexture());
            if ( string.find(p, "Panel%-Button") or string.find(p, "BigButton") ) then
                HDG.StyleButton(f);
                if ( tight and f.hdFill ) then
                    -- Ram i vypln dovnitr tlacitka (velikost a kotvy tlacitka zustavaji puvodni).
                    f:SetBackdrop(nil);
                    local edge = f:CreateTexture(nil, "BACKGROUND");
                    edge:SetTexture(HDG.WHITE);
                    edge:SetVertexColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.9);
                    edge:SetPoint("TOPLEFT", f, "TOPLEFT", 4, -6);
                    edge:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -4, 6);
                    f.hdFill:SetDrawLayer("BORDER");
                    f.hdFill:ClearAllPoints();
                    f.hdFill:SetPoint("TOPLEFT", edge, "TOPLEFT", 1, -1);
                    f.hdFill:SetPoint("BOTTOMRIGHT", edge, "BOTTOMRIGHT", -1, 1);
                end
            else
                -- Radek seznamu kategorii: modre zvyrazneni WoW do zlata.
                local h = f.GetHighlightTexture and f:GetHighlightTexture();
                if ( h and string.find(Path(h), "Highlight") ) then
                    h:SetVertexColor(0.85, 0.6, 0.25);
                end
            end
        end
    end
    local kids = { f:GetChildren() };
    for _, c in pairs(kids) do
        Sweep(c, depth + 1, tight);
    end
end

local driver = CreateFrame("Frame", "HdOptionsDriver", GlueParent);
local waited = 0;
driver:SetScript("OnUpdate", function(self, elapsed)
    waited = waited + ( elapsed or 0 );
    if ( waited < 0.2 ) then return; end
    waited = 0;
    for _, name in pairs(WINDOWS) do
        local f = getglobal(name);
        if ( f and f:IsVisible() ) then
            Sweep(f, 0, TIGHT[name]);
            HeroDefense_SkinControls(f);
        end
    end
end);

-- Hned pri nacteni, at se okno poprve neukaze v puvodnim vzhledu.
for _, name in pairs(WINDOWS) do
    local f = getglobal(name);
    if ( f ) then
        Sweep(f, 0, TIGHT[name]);
        HeroDefense_SkinControls(f);
    end
end

-- Jazyk hry (HdLang.lua): tlacitko na listku pod rozcestnikem nastaveni (otevira ho Nastaveni na
-- prihlasovaci obrazovce i v menu). Prepnuti prepise vsechny napisy hned.
if ( HeroDefense_Lang and OptionsSelectFrame ) then
    -- OptionsSelectFrame je pres celou obrazovku; okno rozcestniku je jeho dite.
    local box;
    for _, c in pairs({ OptionsSelectFrame:GetChildren() }) do
        local h = c.GetHeight and c:GetHeight() or 0;
        if ( c:GetObjectType() == "Frame" and h > 100 and h < 400 ) then box = c; end
    end
    local strip = HDG.Panel("HdLangStrip", OptionsSelectFrame, 240, 62);
    if ( box ) then
        strip:SetPoint("TOP", box, "BOTTOM", 0, -6);
    else
        strip:SetPoint("TOP", OptionsSelectFrame, "CENTER", 0, -120);
    end
    local b = HDG.Button("HdLangButton", strip, HeroDefense_Lang.Label(), 200, 38);
    b:SetPoint("CENTER", strip, "CENTER", 0, 0);
    b:SetScript("OnClick", function()
        PlaySound("gsTitleOptionOK");
        HeroDefense_Lang.Toggle();
    end);
    HeroDefense_Lang.OnChange(function() b:SetText(HeroDefense_Lang.Label()); end);
end
