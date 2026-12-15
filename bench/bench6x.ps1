<#
  bench6x.ps1 - GRIDE's C6747 toolchain against TI's, for speed and size (docs\Runtime_Design.md 11). Each test of
  bench6x.cpp is built twice at -O2 -

    GRIDE   cpp11 -arch tms6747, asm6x, lnk6x with rts6x.lib
    TI      cl6x -mv6740 --abi=eabi, TI's linker with TI's run-time support library

  - with the same memory map, and both programs are run by GRIDE's sim6747, whose cycles from main to exit are
  the measure: one simulator, so the two are counted alike. Beside the cycles: the bytes of code (the sections
  that execute) and of constant and initialised data each program loads, the seconds each chain took to build
  it, and whether the two printed the same check - a test whose checks differ did not do the same work, and its
  ratio says nothing until that is read.

  A ratio is GRIDE / TI: below 1, GRIDE's is the faster or the smaller. Tests 1-19 are the library's (RTS6x
  against TI's), 20-40 the compiler's (cpp11 against cl6x).

    .\bench6x.ps1 [-Cgt <TI compiler folder>] [-Bin <GRIDE toolchain folder>] [-Tests 1,2,20] [-Library <TI library>]
                  [-Level -O2] [-Record <title>]

  -Library: TI's exceptions-enabled library, which the C++ tests that throw need (tests\oracle-ti.ps1 says how
  it is made); without it rts6740_elf.lib is linked and those tests are "refused" on TI's side.
  -Record appends the table to results.md under the title. Without CCS the script says so and exits 0.
#>
param([string]$Cgt = "", [string]$Bin = "", [int[]]$Tests = @(), [string]$Library = "rts6740_elf.lib", [string]$Level = "-O2", [string]$Record = "")
Import-Module Microsoft.PowerShell.Utility
$ErrorActionPreference = 'Continue'     # a tool's line on stderr is not this script's failure
$here = $PSScriptRoot
$repo = (Resolve-Path (Join-Path $here '..\..\..\..')).Path
if (-not $Bin) { $Bin = (Resolve-Path (Join-Path $repo 'GRIDEd\x64\Release')).Path }
if (-not $Cgt) {
    $found = @(Get-ChildItem 'C:\ti' -Directory -Filter 'ccs*' -ErrorAction SilentlyContinue |
               ForEach-Object { Get-ChildItem (Join-Path $_.FullName 'tools\compiler') -Directory -Filter 'ti-cgt-c6000_*' -ErrorAction SilentlyContinue } |
               Sort-Object Name)
    if ($found.Count -eq 0) { "no TI C6000 compiler under C:\ti\ccs*\tools\compiler (-Cgt names one): nothing to measure against"; exit 0 }
    $Cgt = $found[-1].FullName
}
$cl = Join-Path $Cgt 'bin\cl6x.exe'
$src = Join-Path $here 'bench6x.cpp'
if ($Tests.Count -eq 0) { $Tests = 1..40 }
$work = Join-Path $env:TEMP 'rts6x-bench6x'
if (Test-Path $work) { Remove-Item $work -Recurse -Force }
New-Item -ItemType Directory $work | Out-Null
$map = @('--rom_model', '--stack_size=0x100000', '--heap_size=0x1000000', 'MEMORY', '{', '    RAM : origin = 0xC0000000, length = 0x04000000', '}',
  'SECTIONS', '{', '    .text        > RAM', '    .const       > RAM', '    .data        > RAM', '    .bss         > RAM',
  '    .far         > RAM', '    .fardata     > RAM', '    .neardata    > RAM', '    .rodata      > RAM', '    .cinit       > RAM',
  '    .init_array  > RAM', '    .switch      > RAM', '    .cio         > RAM', '    .stack       > RAM', '    .sysmem      > RAM')
($map + @('    .vm6747.eh   > RAM', '    .c6xabi.exidx > RAM', '    .c6xabi.extab > RAM', '    vectors      > RAM', '}')) | Set-Content -Encoding ASCII (Join-Path $work 'gride-link.cmd')
($map + @('}')) | Set-Content -Encoding ASCII (Join-Path $work 'ti-link.cmd')
$libDir = Join-Path $Cgt 'lib'; $libArg = $Library
if (Test-Path $Library) { $libDir = Split-Path -Parent (Resolve-Path $Library).Path; $libArg = Split-Path -Leaf $Library }

# The bytes a program loads: its sections that execute, and its other sections with contents (ELF32, little-endian).
function Sizes([string]$file) {
    $b = [IO.File]::ReadAllBytes($file)
    $shoff = [BitConverter]::ToUInt32($b, 0x20); $entsize = [BitConverter]::ToUInt16($b, 0x2E); $n = [BitConverter]::ToUInt16($b, 0x30)
    $code = 0; $data = 0
    for ($i = 0; $i -lt $n; $i++) {
        $at = $shoff + $i * $entsize
        $type = [BitConverter]::ToUInt32($b, $at + 4); $flags = [BitConverter]::ToUInt32($b, $at + 8); $size = [BitConverter]::ToUInt32($b, $at + 20)
        if (($flags -band 2) -eq 0 -or $type -ne 1) { continue }
        if ($flags -band 4) { $code += $size } else { $data += $size }
    }
    return @{ code = $code; data = $data }
}
function Run([string]$out) {
    $said = @(& (Join-Path $Bin 'sim6747.exe') --run -c --max-cycles 2000000000 $out 2>&1 | ForEach-Object { "$_" })
    $cycles = -1; $text = ''
    foreach ($l in $said) { if ($l -match '^CYCLES count=(\d+)') { $cycles = [long]$Matches[1] } elseif ($l -match '^sim6747:') { $text = $l } elseif (-not $text) { $text = $l } }
    return @{ cycles = $cycles; text = $text.Trim() }
}
function Gride([int]$t) {
    $tag = Join-Path $work "g$t"
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $o = & (Join-Path $Bin 'cpp11.exe') -S $src -o "$tag.s" -arch tms6747 $Level -nologo "-DTEST=$t" 2>&1
    if ($LASTEXITCODE -eq 0) { $o = & (Join-Path $Bin 'asm6x.exe') "$tag.s" -o "$tag.obj" 2>&1 }
    if ($LASTEXITCODE -eq 0) { $o = & (Join-Path $Bin 'lnk6x.exe') -mv6740 --abi=eabi -i (Join-Path $Bin 'lib\tms6747') "$work\gride-link.cmd" "$tag.obj" -l rts6x.lib -o "$tag.out" 2>&1 }
    if ($LASTEXITCODE -ne 0) { return @{ failed = (@($o | ForEach-Object { "$_" }) -join ' ') } }
    $r = Run "$tag.out"; $r.seconds = $sw.Elapsed.TotalSeconds; $s = Sizes "$tag.out"; $r.code = $s.code; $r.data = $s.data
    return $r
}
function Ti([int]$t) {
    $tag = Join-Path $work "t$t"
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $o = & $cl -mv6740 --abi=eabi $Level -q --exceptions --rtti "-I`"$Cgt\include`"" "--obj_directory=`"$work`"" "-DTEST=$t" "`"$src`"" -z -c "-i`"$libDir`"" "`"$work\ti-link.cmd`"" -l $libArg -o "`"$tag.out`"" 2>&1
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path "$tag.out")) { return @{ failed = (@($o | ForEach-Object { "$_" } | Where-Object { $_ -match 'error|undefined|unresolved' } | Select-Object -First 2) -join ' ') } }
    $r = Run "$tag.out"; $r.seconds = $sw.Elapsed.TotalSeconds; $s = Sizes "$tag.out"; $r.code = $s.code; $r.data = $s.data
    return $r
}

$head = "| # | Test | GRIDE cycles | TI cycles | Ratio | GRIDE code | TI code | Ratio | GRIDE data | TI data | Build s, GRIDE / TI | Same check |"
$rows = @($head, "|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|")
$head
$ratios = @(); $sizes = @()
foreach ($t in $Tests) {
    $g = Gride $t; $i = Ti $t
    $name = if ($g.text) { ($g.text -split ' ')[0] } elseif ($i.text) { ($i.text -split ' ')[0] } else { "test $t" }
    if ($g.failed -or $i.failed) {
        $row = "| $t | $name | $(if ($g.failed) { 'refused' } else { $g.cycles }) | $(if ($i.failed) { 'refused' } else { $i.cycles }) | | | | | | | | $(if ($g.failed) { 'GRIDE: ' + $g.failed.Substring(0, [Math]::Min(90, $g.failed.Length)) } else { 'TI: ' + $i.failed.Substring(0, [Math]::Min(90, $i.failed.Length)) }) |"
    } else {
        $same = if ($g.text -eq $i.text) { 'yes' } else { "no: $($g.text) / $($i.text)" }
        $cr = if ($i.cycles -gt 0 -and $g.cycles -gt 0) { $g.cycles / $i.cycles } else { 0 }
        if ($same -eq 'yes' -and $cr -gt 0) { $ratios += $cr; $sizes += ($g.code / $i.code) }
        $row = "| {0} | {1} | {2:N0} | {3:N0} | {4:N2} | {5:N0} | {6:N0} | {7:N2} | {8:N0} | {9:N0} | {10:N1} / {11:N1} | {12} |" -f $t, $name, $g.cycles, $i.cycles, $cr, $g.code, $i.code, ($g.code / $i.code), $g.data, $i.data, $g.seconds, $i.seconds, $same
    }
    $rows += $row; $row
}
function GeoMean($v) { if ($v.Count -eq 0) { return 0 }; $s = 0.0; foreach ($x in $v) { $s += [Math]::Log($x) }; return [Math]::Exp($s / $v.Count) }
$sum = "{0} tests with the same check: the geometric mean of the cycle ratios {1:N2}, of the code-size ratios {2:N2} (GRIDE / TI)" -f $ratios.Count, (GeoMean $ratios), (GeoMean $sizes)
$sum
if ($Record) {
    $versions = "$((& (Join-Path $Bin 'cpp11.exe') --version | Select-Object -First 1)); TI's $(((& $cl --help 2>&1 | Select-Object -First 1).ToString().Trim()) -replace '\s+', ' '), $libArg; $Level"
    Add-Content -Encoding ASCII (Join-Path $here 'results.md') (@("", "## $(Get-Date -Format 'yyyy-MM-dd HH:mm') $Record", "", $versions, "") + $rows + @("", $sum))
}
exit 0
