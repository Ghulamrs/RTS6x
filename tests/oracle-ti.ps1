<#
  oracle-ti.ps1 - RTS6x's tests asked of TI's own compiler and runtime, where Code Composer Studio is installed
  (docs\Runtime_Design.md 11). Each source of tests.list (or the files given) is compiled by TI's cl6x for the
  C6740 EABI, linked by TI's linker with TI's run-time support library and the same memory map c6747.ps1 writes,
  and run by GRIDE's sim6747; what it prints, and "exit <main's status>", is set beside the expectation RTS6x is
  held to - <name>.c6747.expected or <name>.expected. So each line of the answer is one of

    same       TI's runtime prints what RTS6x is expected to print
    differs    it prints otherwise: a place where RTS6x and TI's runtime part, to be read - neither is wrong at once
    refused    TI's compiler or linker does not take the program (cl6x 8.2 reads C++03, not C++11; a Microsoft name)

  TI's tools are an oracle here and nothing of theirs is copied: the script reads their output. It is not part of
  the gate - a machine without CCS has nothing to run it with, and it then says so and exits 0.

    .\oracle-ti.ps1 [-Cgt <TI compiler folder>] [-Bin <GRIDE toolchain folder>] [-Filter <regex>] [-Levels -O0,-O2]
                    [-Library <TI library, by name or path>] [-Sources <files>] [-Show]

  -Library: rts6740_elf.lib by default. A program that throws needs TI's exceptions-enabled library, which CCS does
  not ship built; TI's mklib makes it (--pattern=rts6740_elf_eh.lib --install_to=<a folder of yours>), and
  -Library takes its path. -Show prints what TI's runtime printed for a program that differs.
#>
param([string]$Cgt = "", [string]$Bin = "", [string]$Filter = "", [string]$Levels = "-O0,-O2", [string]$Library = "rts6740_elf.lib",
      [string[]]$Sources = @(), [switch]$Show)
Import-Module Microsoft.PowerShell.Utility
$ErrorActionPreference = 'Continue'     # a compiler's warning on stderr is not this script's failure
$here = $PSScriptRoot
$repo = (Resolve-Path (Join-Path $here '..\..\..\..')).Path
if (-not $Bin) { $Bin = (Resolve-Path (Join-Path $repo 'GRIDEd\x64\Release')).Path }
if (-not $Cgt) {
    $found = @(Get-ChildItem 'C:\ti' -Directory -Filter 'ccs*' -ErrorAction SilentlyContinue |
               ForEach-Object { Get-ChildItem (Join-Path $_.FullName 'tools\compiler') -Directory -Filter 'ti-cgt-c6000_*' -ErrorAction SilentlyContinue } |
               Sort-Object Name)
    if ($found.Count -eq 0) { "no TI C6000 compiler under C:\ti\ccs*\tools\compiler (-Cgt names one): nothing to ask"; exit 0 }
    $Cgt = $found[-1].FullName
}
$cl = Join-Path $Cgt 'bin\cl6x.exe'
if (-not (Test-Path $cl)) { throw "cl6x.exe is not in $Cgt\bin" }
$sim = Join-Path $Bin 'sim6747.exe'
$work = Join-Path $env:TEMP 'rts6x-oracle-ti'
if (Test-Path $work) { Remove-Item $work -Recurse -Force }
New-Item -ItemType Directory $work | Out-Null
@('--rom_model', '--stack_size=0x100000', '--heap_size=0x1000000', 'MEMORY', '{', '    RAM : origin = 0xC0000000, length = 0x04000000', '}',
  'SECTIONS', '{', '    .text        > RAM', '    .const       > RAM', '    .data        > RAM', '    .bss         > RAM',
  '    .far         > RAM', '    .fardata     > RAM', '    .neardata    > RAM', '    .rodata      > RAM', '    .cinit       > RAM',
  '    .init_array  > RAM', '    .switch      > RAM', '    .cio         > RAM', '    .stack       > RAM', '    .sysmem      > RAM',
  '}') | Set-Content -Encoding ASCII (Join-Path $work 'ti-link.cmd')
$libDir = Join-Path $Cgt 'lib'
$libArg = $Library
if (Test-Path $Library) { $libDir = Split-Path -Parent (Resolve-Path $Library).Path; $libArg = Split-Path -Leaf $Library }

if ($Sources.Count -eq 0) {
    $Sources = @(Get-Content (Join-Path $here 'tests.list') | Where-Object { $_.Trim() -ne '' -and -not $_.StartsWith('#') } | ForEach-Object { Join-Path $repo $_ })
}
$Sources = @($Sources | Where-Object { -not $Filter -or $_ -match $Filter })
"TI's $((& $cl --help 2>&1 | Select-Object -First 1).ToString().Trim()), $libArg; $($Sources.Count) sources"
$count = @{ same = 0; differs = 0; refused = 0 }
foreach ($src in $Sources) {
    $src = (Resolve-Path $src).Path
    $name = [IO.Path]::GetFileNameWithoutExtension($src)
    $expectedFile = [IO.Path]::ChangeExtension($src, '.c6747.expected')
    if (-not (Test-Path $expectedFile)) { $expectedFile = [IO.Path]::ChangeExtension($src, '.expected') }
    $want = if (Test-Path $expectedFile) { ([IO.File]::ReadAllText($expectedFile)).Replace("`r`n", "`n").TrimEnd() } else { $null }
    foreach ($level in ($Levels -split ',')) {
        $tag = "$name$level"
        $out = Join-Path $work "$tag.out"
        $cpp = if ([IO.Path]::GetExtension($src) -ne '.c') { @('--exceptions', '--rtti') } else { @() }
        $a = @('-mv6740', '--abi=eabi', $level, '-q', "-I`"$Cgt\include`"", "--obj_directory=`"$work`"") + $cpp +
             @("`"$src`"", '-z', '-c', "-i`"$libDir`"", "`"$work\ti-link.cmd`"", '-l', $libArg, '-o', "`"$out`"")
        $said = @(& $cl @a 2>&1 | ForEach-Object { "$_" })
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path $out)) {
            $why = @($said | Where-Object { $_ -match 'error|undefined|unresolved|^\s+\S+\s+\S+\.obj' } | Select-Object -First 3) -join ' / '
            "{0,-22} {1,-4} refused   {2}" -f $name, $level, $(if ($why.Length -gt 150) { $why.Substring(0, 150) } else { $why })
            $count.refused++; continue
        }
        $got = @(& $sim --run --main-status $out 2>$null | ForEach-Object { "$_" }) -join "`n"
        $got = ($got.Replace("`r", "") + "`nexit $LASTEXITCODE").TrimStart("`n").TrimEnd()
        [IO.File]::WriteAllText((Join-Path $work "$tag.said"), $got)
        if ($null -ne $want -and $got -eq $want) { "{0,-22} {1,-4} same" -f $name, $level; $count.same++; continue }
        $count.differs++
        if ($null -eq $want) { "{0,-22} {1,-4} differs   (no expectation beside the source)" -f $name, $level }
        else {
            $w = $want -split "`n"; $g = $got -split "`n"; $at = 0
            while ($at -lt $w.Count -and $at -lt $g.Count -and $w[$at] -eq $g[$at]) { $at++ }
            "{0,-22} {1,-4} differs   line {2}: RTS6x '{3}', TI '{4}'" -f $name, $level, ($at + 1), $(if ($at -lt $w.Count) { $w[$at] } else { '<end>' }), $(if ($at -lt $g.Count) { $g[$at] } else { '<end>' })
        }
        if ($Show) { $got -split "`n" | ForEach-Object { "    | $_" } }
    }
}
"{0} same, {1} differ, {2} refused; what TI's runtime printed: {3}\*.said" -f $count.same, $count.differs, $count.refused, $work
exit 0
