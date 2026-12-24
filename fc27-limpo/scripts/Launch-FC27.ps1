# ============================================================
#  EA FC 27 Limpo - Launch-FC27.ps1
#  Gerado pelo instalador "EA FC 27 Limpo".
#  Abre o EA SPORTS FC 27 limpo: coloca o monitor principal na
#  resolucao e frequencia escolhidas, aplica o arquivo mestre
#  sobre o fcsetup.ini, abre o jogo e fica vigiando escondido
#  para reaplicar o mestre assim que o jogo fecha.
# ============================================================
param(
    [int]$Width = {{WIDTH}},
    [int]$Height = {{HEIGHT}},
    [int]$TargetHz = {{HZ}},
    [string]$MasterName = '{{MASTER}}',
    [string]$GameDir = '{{GAMEDIR}}',
    [switch]$WatchOnly
)

$fcData = Join-Path $env:LOCALAPPDATA 'EA SPORTS FC 27'
$master = Join-Path $fcData $MasterName
$target = Join-Path $fcData 'fcsetup.ini'

function Restore-MasterIni {
    if (Test-Path -LiteralPath $master) {
        if (Test-Path -LiteralPath $target) { attrib -r "$target" 2>$null }
        Copy-Item -LiteralPath $master -Destination $target -Force
        try { (Get-Item -LiteralPath $target).LastWriteTime = Get-Date } catch { }
        return $true
    }
    return $false
}

# ---------- Vigia oculto: espera o jogo abrir e depois fechar ----------
if ($WatchOnly) {
    $waited = 0
    while (-not (Get-Process -Name 'FC27*' -ErrorAction SilentlyContinue) -and $waited -lt 120) {
        Start-Sleep -Seconds 2
        $waited += 2
    }
    while (Get-Process -Name 'FC27*' -ErrorAction SilentlyContinue) {
        Start-Sleep -Seconds 3
    }
    Start-Sleep -Seconds 2
    [void](Restore-MasterIni)
    exit 0
}

# ---------- Abertura normal ----------
try { $host.UI.RawUI.WindowTitle = "FC 27 (${TargetHz}Hz Limpo)" } catch { }

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class DisplayFix {
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    public struct DEVMODE {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmDeviceName;
        public short dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
        public int dmFields, dmPositionX, dmPositionY, dmDisplayOrientation, dmDisplayFixedOutput;
        public short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmFormName;
        public short dmLogPixels;
        public int dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
    }
    [DllImport("user32.dll")] public static extern bool EnumDisplaySettings(string dev, int mode, ref DEVMODE dm);
    [DllImport("user32.dll")] public static extern int ChangeDisplaySettings(ref DEVMODE dm, int flags);
    public static int SetHz(int w, int h, int hz) {
        DEVMODE dm = new DEVMODE();
        dm.dmSize = (short)Marshal.SizeOf(typeof(DEVMODE));
        if (!EnumDisplaySettings(null, -1, ref dm)) return -99;
        dm.dmPelsWidth = w; dm.dmPelsHeight = h; dm.dmDisplayFrequency = hz;
        dm.dmFields = 0x80000 | 0x100000 | 0x400000;
        return ChangeDisplaySettings(ref dm, 0);
    }
}
"@

Write-Host "============================================" -ForegroundColor Cyan
$r = [DisplayFix]::SetHz($Width, $Height, $TargetHz)
if ($r -eq 0) {
    Write-Host " 1) Monitor configurado em ${Width}x${Height} ${TargetHz}Hz" -ForegroundColor Green
} else {
    Write-Host " 1) Aviso: o monitor nao aceitou ${Width}x${Height} ${TargetHz}Hz (codigo $r)." -ForegroundColor Yellow
    Write-Host "    O jogo vai continuar abrindo normalmente." -ForegroundColor Yellow
}

if (Restore-MasterIni) {
    Write-Host " 2) OK! $MasterName aplicado!" -ForegroundColor Green
} else {
    Write-Host " ERRO: $MasterName nao encontrado em $fcData" -ForegroundColor Red
    Write-Host " Abra o instalador EA FC 27 Limpo e clique em Instalar de novo." -ForegroundColor Red
}

$exe = $null
if ($GameDir -and (Test-Path -LiteralPath $GameDir)) {
    $exe = Get-ChildItem -LiteralPath $GameDir -Filter 'FC27*.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $exe) {
        $exe = Get-ChildItem -LiteralPath $GameDir -Filter '*.exe' -ErrorAction SilentlyContinue | Where-Object { $_.Name -notmatch 'EAAntiCheat|Uninstall|Crash|Touchup|Installer|Setup' } | Select-Object -First 1
    }
}

if ($exe) {
    Write-Host " 3) Abrindo EA SPORTS FC 27..." -ForegroundColor Green
    Write-Host "============================================" -ForegroundColor Cyan
    Start-Process -FilePath $exe.FullName -WorkingDirectory $GameDir
    Start-Process powershell.exe -WindowStyle Hidden -ArgumentList "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$PSCommandPath`" -MasterName `"$MasterName`" -WatchOnly"
    Start-Sleep -Milliseconds 1800
} else {
    Write-Host " ERRO: FC27.exe nao encontrado em: $GameDir" -ForegroundColor Red
    Write-Host " Se o jogo mudou de pasta, abra o instalador EA FC 27 Limpo e instale de novo." -ForegroundColor Red
    Start-Sleep -Seconds 8
}
