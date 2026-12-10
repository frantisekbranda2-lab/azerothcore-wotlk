# Argent Stand: obrazky stranek tutorialu (addon/HeroDefense/Tutorial.lua).
# Ze screenshotu hry vyrizne casti, slozi je na platno stranky (720 x 600), nakresli zlate zvyrazneni
# a ulozi jako TGA s paletou (klient cte typ 9: paleta 256 barev, RLE) a jako PNG na prohlednuti.
#
#   powershell -File sestav_obrazky.ps1 -Zdroj C:\HeroDefense\Screenshots -Cil <addon>\Tutorial [-Nahled <slozka>]
#
# Zdrojove screenshoty nejsou v gitu (33 MB), ma je Adam. Souradnice vyrezu a zvyrazneni jsou
# v bodech zdrojoveho screenshotu: kdyz se screenshot vymeni za jiny, je potreba je zmerit znovu.
param(
    [string]$Zdroj = 'C:\HeroDefense\Screenshots',
    [Parameter(Mandatory = $true)][string]$Cil,
    [string]$Nahled = '',
    [int[]]$Jen = @()
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$W = 720; $H = 600

# Zkratky souboru.
$Soubory = @{
    trh      = 'Black market trader, elite sender NPC.png'
    boss     = 'Boss wave.png'
    hrad     = 'Castle health, game end conditions.png'
    rasa     = 'Choose class.png'
    start    = 'Choose talent trait.png'
    meter    = 'Damage meter.png'
    oko      = 'Eye camera mode (spectate).png'
    goldy    = 'Gold, investments.png'
    mrtvy    = 'Hero dead, units advancing to castle.png'
    level    = 'Hero level up, picking ability, rarity of abilities.png'
    boj      = 'Hero positioning when wave starts (difference between ranged, melee and tank hero).png'
    batoh    = 'Items - rarity, backpack.png'
    legenda  = 'Items - unique legendary items specific for class, item comparsion.png'
    upgrade  = 'Jednotka - upgrade.png'
    vyber    = 'Jednotka - vyber (upgrade, demolish).png'
    lobby    = 'Join lobby.png'
    loot     = 'Loot from monsters.png'
    vlna1    = 'Next wave info, map.png'
    tank     = 'Postavena jednotka (tank - oznacen).png'
    stavba   = 'Postavit jednotku (kruh na zemi).png'
    banka    = 'Shared bank.png'
    lobby2   = 'Start game.png'
    talenty  = 'Talent points - traits.png'
    shora    = 'Top-down camera mode.png'
    vlna8    = 'Types of monsters (shown in the next wave info panel).png'
    lista    = 'Units + spellbar (Auto attack), general UI.png'
    odpocet  = 'Wave countdown, ready button.png'
}

# Stranky: kazda ma dily. Dil = zdroj, vyrez ve zdroji (x, y, sirka, vyska), misto na platne
# (x, y, sirka, vyska) a zvyrazneni ve zdroji (x, y, sirka, vyska[, cislo stitku]).
$Stranky = @(
    @{ n = 1; dily = @(
        @{ z = 'odpocet'; vyrez = 196, 8, 740, 196; kam = 0, 0, 720, 191; zvyr = @(@(248, 68, 636, 30), @(248, 104, 108, 26)) },
        @{ z = 'boss'; vyrez = 48, 0, 1040, 580; kam = 0, 199, 720, 401; zvyr = @(, @(225, 13, 676, 78)) }
    ) },
    @{ n = 2; dily = @(
        @{ z = 'lobby'; vyrez = 990, 832, 699, 275; kam = 0, 0, 720, 283; zvyr = @(, @(1163, 1044, 176, 36)) },
        @{ z = 'rasa'; vyrez = 40, 55, 1300, 558; kam = 0, 291, 720, 309; zvyr = @() }
    ) },
    @{ n = 3; dily = @(
        @{ z = 'stavba'; vyrez = 0, 196, 1194, 643; kam = 0, 0, 720, 388; zvyr = @(@(346, 716, 546, 100), @(404, 222, 142, 62)) },
        @{ z = 'vyber'; vyrez = 290, 458, 675, 191; kam = 0, 396, 720, 204; zvyr = @(@(410, 574, 420, 36), @(410, 612, 420, 36)) }
    ) },
    @{ n = 4; dily = @(
        @{ z = 'hrad'; vyrez = 0, 10, 688, 230; kam = 0, 0, 720, 241; zvyr = @(@(150, 102, 184, 28), @(222, 149, 238, 30)) },
        @{ z = 'vlna8'; vyrez = 330, 322, 332, 177; kam = 0, 262, 430, 229; zvyr = @(@(352, 366, 290, 30), @(362, 447, 260, 24)) },
        @{ z = 'vlna8'; vyrez = 404, 6, 248, 306; kam = 448, 249, 264, 325; zvyr = @(, @(476, 228, 44, 44)) }
    ) },
    @{ n = 5; dily = @(
        @{ z = 'lista'; vyrez = 40, 370, 800, 318; kam = 0, 0, 720, 286; zvyr = @(@(86, 588, 300, 60), @(386, 590, 58, 58)) },
        @{ z = 'boj'; vyrez = 0, 285, 1168, 497; kam = 0, 294, 720, 306; zvyr = @() }
    ) },
    @{ n = 6; dily = @(
        @{ z = 'level'; vyrez = 120, 150, 900, 425; kam = 0, 0, 720, 340; zvyr = @(@(328, 184, 80, 24), @(595, 184, 72, 24), @(880, 184, 56, 24), @(552, 533, 160, 40)) },
        @{ z = 'talenty'; vyrez = 20, 58, 756, 296; kam = 39, 348, 643, 252; zvyr = @(@(262, 62, 272, 34), @(176, 274, 72, 74)) }
    ) },
    @{ n = 7; dily = @(
        @{ z = 'goldy'; vyrez = 0, 14, 228, 172; kam = 0, 0, 339, 256; zvyr = @(@(22, 78, 202, 48), @(8, 148, 214, 32)) },
        @{ z = 'trh'; vyrez = 10, 140, 495, 340; kam = 347, 0, 373, 256; zvyr = @(@(265, 200, 216, 36), @(262, 256, 222, 66)) },
        @{ z = 'trh'; vyrez = 500, 330, 1000, 467; kam = 0, 264, 720, 336; zvyr = @(@(935, 606, 110, 142, 1), @(1048, 498, 74, 162, 2)) }
    ) },
    @{ n = 8; dily = @(
        @{ z = 'legenda'; vyrez = 0, 88, 878, 404; kam = 0, 0, 720, 331; zvyr = @(@(282, 98, 300, 28), @(284, 283, 320, 58)) },
        @{ z = 'loot'; vyrez = 150, 80, 520, 364; kam = 0, 339, 373, 261; zvyr = @(, @(300, 285, 156, 78)) },
        @{ z = 'banka'; vyrez = 75, 92, 535, 412; kam = 381, 339, 339, 261; zvyr = @() }
    ) },
    @{ n = 9; dily = @(
        @{ z = 'mrtvy'; vyrez = 0, 0, 2558, 1267; kam = 0, 0, 720, 357; zvyr = @(
            @(23, 23, 304, 96, 1), @(716, 28, 216, 114, 2), @(946, 28, 668, 114, 3), @(1634, 28, 208, 148, 4),
            @(2296, 23, 239, 275, 5), @(2188, 526, 350, 133, 6), @(23, 960, 403, 290, 7), @(904, 960, 750, 134, 8),
            @(904, 1137, 750, 113, 9)) },
        @{ z = 'lista'; vyrez = 455, 574, 345, 86; kam = 0, 365, 445, 111; zvyr = @() },
        @{ z = 'odpocet'; vyrez = 0, 22, 445, 124; kam = 0, 484, 445, 116; zvyr = @(, @(20, 64, 173, 70)) },
        @{ z = 'meter'; vyrez = 0, 0, 356, 313; kam = 453, 365, 267, 235; zvyr = @() }
    ) }
)
function Cesta-Zaoblena([single]$x, [single]$y, [single]$w, [single]$h, [single]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = 2 * $r
    $p.AddArc($x, $y, $d, $d, 180, 90)
    $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure()
    return $p
}

# Zlate zvyrazneni: mekka zare z nekolika sirokych pruhlednych tahu a ostry svetly okraj.
function Kresli-Zvyrazneni($g, [single]$x, [single]$y, [single]$w, [single]$h, $cislo) {
    $r = [Math]::Min(9, [Math]::Min($w, $h) / 3)
    $p = Cesta-Zaoblena $x $y $w $h $r
    foreach ($t in @(@(17, 16), @(13, 26), @(9, 42), @(6, 70))) {
        $pen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb($t[1], 255, 196, 48)), $t[0]
        $pen.LineJoin = 'Round'
        $g.DrawPath($pen, $p); $pen.Dispose()
    }
    $pen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 255, 214, 92)), 2.4
    $pen.LineJoin = 'Round'
    $g.DrawPath($pen, $p); $pen.Dispose(); $p.Dispose()
    if ($null -ne $cislo) {
        $cx = $x - 4; $cy = $y - 4; $d = 22
        if ($cx - $d / 2 -lt 1) { $cx = 1 + $d / 2 }
        if ($cy - $d / 2 -lt 1) { $cy = 1 + $d / 2 }
        $b1 = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 24, 18, 8))
        $b2 = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 255, 208, 80))
        $g.FillEllipse($b1, $cx - $d / 2 - 2, $cy - $d / 2 - 2, $d + 4, $d + 4)
        $g.FillEllipse($b2, $cx - $d / 2, $cy - $d / 2, $d, $d)
        $font = New-Object System.Drawing.Font 'Arial', 13, ([System.Drawing.FontStyle]::Bold), ([System.Drawing.GraphicsUnit]::Pixel)
        $fmt = New-Object System.Drawing.StringFormat
        $fmt.Alignment = 'Center'; $fmt.LineAlignment = 'Center'
        $g.DrawString([string]$cislo, $font, $b1, (New-Object System.Drawing.RectangleF ($cx - $d / 2), ($cy - $d / 2 + 1), $d, $d), $fmt)
        $font.Dispose(); $fmt.Dispose(); $b1.Dispose(); $b2.Dispose()
    }
}

function Sestav-Stranku($stranka) {
    $bmp = New-Object System.Drawing.Bitmap $W, $H, ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.InterpolationMode = 'HighQualityBicubic'
    $g.PixelOffsetMode = 'HighQuality'
    $bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, $W, $H),
        ([System.Drawing.Color]::FromArgb(20, 17, 13)), ([System.Drawing.Color]::FromArgb(9, 8, 6)), 90
    $g.FillRectangle($bg, 0, 0, $W, $H); $bg.Dispose()
    foreach ($d in $stranka.dily) {
        $src = [System.Drawing.Image]::FromFile((Join-Path $Zdroj $Soubory[$d.z]))
        $v = $d.vyrez; $k = $d.kam
        $ia = New-Object System.Drawing.Imaging.ImageAttributes
        $ia.SetWrapMode('TileFlipXY')      # bez tmaveho lemu na krajich pri zmensovani
        $g.DrawImage($src, (New-Object System.Drawing.Rectangle $k[0], $k[1], $k[2], $k[3]), $v[0], $v[1], $v[2], $v[3],
            ([System.Drawing.GraphicsUnit]::Pixel), $ia)
        $ia.Dispose(); $src.Dispose()
        $ram = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 118, 96, 56)), 1
        $g.DrawRectangle($ram, $k[0] + 0.5, $k[1] + 0.5, $k[2] - 1, $k[3] - 1); $ram.Dispose()
        $sx = $k[2] / $v[2]; $sy = $k[3] / $v[3]
        $g.SetClip((New-Object System.Drawing.Rectangle $k[0], $k[1], $k[2], $k[3]))
        foreach ($z in $d.zvyr) {
            $cislo = $null; if ($z.Count -ge 5) { $cislo = $z[4] }
            Kresli-Zvyrazneni $g ($k[0] + ($z[0] - $v[0]) * $sx) ($k[1] + ($z[1] - $v[1]) * $sy) ($z[2] * $sx) ($z[3] * $sy) $cislo
        }
        $g.ResetClip()
    }
    $g.Dispose()
    return $bmp
}


# TGA s paletou (typ 9: 256 barev, RLE, radky shora). Paleta se pocita pro kazdy obrazek zvlast
# (median cut nad barvami obrazku), bez rozptylu: sum z rozptylu by se pri zmene velikosti v okne
# rozmazal a RLE by nepomohlo.
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;

public static class HdTga
{
    sealed class Box
    {
        public int From, To;            // usek pole barev
        public long Count;
        public int RMin, RMax, GMin, GMax, BMin, BMax;
        public long Score;
    }

    static void Measure(Box b, int[] colors, int[] counts)
    {
        b.RMin = b.GMin = b.BMin = 255; b.RMax = b.GMax = b.BMax = 0; b.Count = 0;
        for (int i = b.From; i < b.To; i++)
        {
            int c = colors[i];
            int r = (c >> 16) & 255, g = (c >> 8) & 255, bl = c & 255;
            if (r < b.RMin) b.RMin = r; if (r > b.RMax) b.RMax = r;
            if (g < b.GMin) b.GMin = g; if (g > b.GMax) b.GMax = g;
            if (bl < b.BMin) b.BMin = bl; if (bl > b.BMax) b.BMax = bl;
            b.Count += counts[i];
        }
        int range = Math.Max(b.RMax - b.RMin, Math.Max(b.GMax - b.GMin, b.BMax - b.BMin));
        // Velke krabice podle rozsahu, aby tmave prechody a zlate napisy nedostaly malo barev.
        b.Score = (b.To - b.From) > 1 ? (long)range * range * (long)Math.Sqrt(b.Count) : -1;
    }

    public static byte[] Quantize(Bitmap bmp, out byte[] palette)
    {
        int w = bmp.Width, h = bmp.Height;
        var data = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);
        var raw = new byte[data.Stride * h];
        Marshal.Copy(data.Scan0, raw, 0, raw.Length);
        bmp.UnlockBits(data);

        var hist = new Dictionary<int, int>();
        var px = new int[w * h];
        for (int y = 0; y < h; y++)
        {
            int o = y * data.Stride;
            for (int x = 0; x < w; x++, o += 3)
            {
                int c = (raw[o + 2] << 16) | (raw[o + 1] << 8) | raw[o];
                px[y * w + x] = c;
                int n; hist.TryGetValue(c, out n); hist[c] = n + 1;
            }
        }
        var colors = new int[hist.Count];
        var counts = new int[hist.Count];
        int k = 0;
        foreach (var e in hist) { colors[k] = e.Key; counts[k] = e.Value; k++; }

        var boxes = new List<Box>();
        var first = new Box { From = 0, To = colors.Length };
        Measure(first, colors, counts);
        boxes.Add(first);
        while (boxes.Count < 256)
        {
            Box best = null;
            foreach (var b in boxes) if (b.Score > 0 && (best == null || b.Score > best.Score)) best = b;
            if (best == null) break;
            int rr = best.RMax - best.RMin, gr = best.GMax - best.GMin, br = best.BMax - best.BMin;
            int shift = (rr >= gr && rr >= br) ? 16 : (gr >= br ? 8 : 0);
            int len = best.To - best.From;
            var keys = new int[len];
            for (int i = 0; i < len; i++) keys[i] = (colors[best.From + i] >> shift) & 255;
            var idx = new int[len];
            for (int i = 0; i < len; i++) idx[i] = i;
            Array.Sort(keys, idx);
            var c2 = new int[len]; var n2 = new int[len];
            for (int i = 0; i < len; i++) { c2[i] = colors[best.From + idx[i]]; n2[i] = counts[best.From + idx[i]]; }
            Array.Copy(c2, 0, colors, best.From, len); Array.Copy(n2, 0, counts, best.From, len);
            long half = best.Count / 2, acc = 0; int cut = best.From + 1;
            for (int i = best.From; i < best.To - 1; i++)
            {
                acc += counts[i];
                if (acc >= half) { cut = i + 1; break; }
                cut = i + 1;
            }
            var other = new Box { From = cut, To = best.To };
            best.To = cut;
            Measure(best, colors, counts); Measure(other, colors, counts);
            boxes.Add(other);
        }

        palette = new byte[256 * 3];
        var pr = new int[boxes.Count]; var pg = new int[boxes.Count]; var pb = new int[boxes.Count];
        var map = new Dictionary<int, byte>(colors.Length);
        for (int bi = 0; bi < boxes.Count; bi++)
        {
            var b = boxes[bi];
            long r = 0, g = 0, bl = 0, n = 0;
            for (int i = b.From; i < b.To; i++)
            {
                int c = colors[i]; long m = counts[i];
                r += ((c >> 16) & 255) * m; g += ((c >> 8) & 255) * m; bl += (c & 255) * m; n += m;
            }
            if (n == 0) n = 1;
            pr[bi] = (int)((r + n / 2) / n); pg[bi] = (int)((g + n / 2) / n); pb[bi] = (int)((bl + n / 2) / n);
            palette[bi * 3] = (byte)pb[bi]; palette[bi * 3 + 1] = (byte)pg[bi]; palette[bi * 3 + 2] = (byte)pr[bi];
        }
        // Kazda barva na nejblizsi barvu palety (ne nutne na svou krabici).
        for (int i = 0; i < colors.Length; i++)
        {
            int c = colors[i];
            int r = (c >> 16) & 255, g = (c >> 8) & 255, bl = c & 255;
            int bestI = 0; int bestD = int.MaxValue;
            for (int bi = 0; bi < boxes.Count; bi++)
            {
                int dr = r - pr[bi], dg = g - pg[bi], db = bl - pb[bi];
                int d = 2 * dr * dr + 4 * dg * dg + db * db;
                if (d < bestD) { bestD = d; bestI = bi; }
            }
            map[c] = (byte)bestI;
        }
        var outPx = new byte[w * h];
        for (int i = 0; i < px.Length; i++) outPx[i] = map[px[i]];
        return outPx;
    }

    public static long Save(Bitmap bmp, string path)
    {
        byte[] palette;
        var px = Quantize(bmp, out palette);
        int w = bmp.Width, h = bmp.Height;
        using (var fs = new FileStream(path, FileMode.Create))
        {
            var head = new byte[18];
            head[1] = 1;                    // s paletou
            head[2] = 9;                    // paleta + RLE
            head[5] = 0; head[6] = 1;       // 256 polozek palety
            head[7] = 24;                   // polozka palety BGR
            head[12] = (byte)(w & 255); head[13] = (byte)(w >> 8);
            head[14] = (byte)(h & 255); head[15] = (byte)(h >> 8);
            head[16] = 8;
            head[17] = 0x20;                // radky shora
            fs.Write(head, 0, 18);
            fs.Write(palette, 0, palette.Length);
            var row = new List<byte>(w * 2);
            for (int y = 0; y < h; y++)
            {
                row.Clear();
                int x = 0, o = y * w;
                while (x < w)
                {
                    int run = 1;
                    while (x + run < w && run < 128 && px[o + x + run] == px[o + x]) run++;
                    if (run >= 2)
                    {
                        row.Add((byte)(0x80 | (run - 1))); row.Add(px[o + x]); x += run;
                    }
                    else
                    {
                        int start = x; int n = 1; x++;
                        while (x < w && n < 128)
                        {
                            if (x + 1 < w && px[o + x] == px[o + x + 1]) break;
                            n++; x++;
                        }
                        row.Add((byte)(n - 1));
                        for (int i = 0; i < n; i++) row.Add(px[o + start + i]);
                    }
                }
                fs.Write(row.ToArray(), 0, row.Count);
            }
            return fs.Length;
        }
    }

    // Obrazek po prevodu na paletu, na prohlednuti.
    public static Bitmap Preview(Bitmap bmp)
    {
        byte[] palette;
        var px = Quantize(bmp, out palette);
        int w = bmp.Width, h = bmp.Height;
        var o = new Bitmap(w, h, PixelFormat.Format24bppRgb);
        var data = o.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format24bppRgb);
        var raw = new byte[data.Stride * h];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                int p = px[y * w + x] * 3, d = y * data.Stride + x * 3;
                raw[d] = palette[p]; raw[d + 1] = palette[p + 1]; raw[d + 2] = palette[p + 2];
            }
        Marshal.Copy(raw, 0, data.Scan0, raw.Length);
        o.UnlockBits(data);
        return o;
    }
}
"@
New-Item -ItemType Directory -Force $Cil | Out-Null
if ($Nahled) { New-Item -ItemType Directory -Force $Nahled | Out-Null }
foreach ($s in $Stranky) {
    if ($Jen.Count -and $Jen -notcontains $s.n) { continue }
    $bmp = Sestav-Stranku $s
    $jmeno = 'Page{0:00}' -f $s.n
    $bajtu = [HdTga]::Save($bmp, (Join-Path $Cil "$jmeno.tga"))
    if ($Nahled) {
        $bmp.Save((Join-Path $Nahled "$jmeno.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        $p = [HdTga]::Preview($bmp); $p.Save((Join-Path $Nahled "$jmeno.paleta.png"), [System.Drawing.Imaging.ImageFormat]::Png); $p.Dispose()
    }
    $bmp.Dispose()
    "stranka $($s.n): $jmeno.tga, $([int]($bajtu / 1KB)) kB"
}
