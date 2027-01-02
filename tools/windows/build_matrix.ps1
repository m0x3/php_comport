# Builds php_comport 0.4.1 for a matrix of official Windows PHP builds (8.2 - 8.6, x64/x86, TS/NTS)
# using the official binary zip + devel pack (phpize.bat + nmake) and runs the .phpt test suite
# against the official php.exe of each variant.
#
# Prerequisites on the build machine:
#   C:\php_comport\project_030\php_comport  - extension sources (comport.c, php_comport.h, config.w32, config.m4, tests\)
#   C:\php_comport\sdk2                      - php-sdk-binary-tools (phpsdk-vs17-x64.bat / phpsdk-vs17-x86.bat)
#   Visual Studio Build Tools 2022 with MSVC v143 (default) and v142 (14.29, for PHP 8.2/8.3) toolsets
#   Windows 10 SDK
#   Virtual COM port pair COM10 <-> COM11 (COMPORT_TEST_PORT_A / COMPORT_TEST_PORT_B)
#
# Usage:
#   powershell -NoProfile -ExecutionPolicy Bypass -File build_matrix.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File build_matrix.ps1 -Only php8.2.37-x64-ts
#
param(
    [string]$Base = 'C:\php_comport',
    [string]$Project = 'C:\php_comport\project_030\php_comport',
    [string]$Only = ''
)

$ErrorActionPreference = 'Stop'
$downloads = Join-Path $Base 'downloads\matrix'
$variantsRoot = Join-Path $Base 'variants'
$dllOut = Join-Path $variantsRoot 'dlls'
$logFile = Join-Path $variantsRoot 'matrix-log-0.4.1.txt'
New-Item -ItemType Directory -Force -Path $downloads, $variantsRoot, $dllOut | Out-Null

function Write-Log([string]$msg) {
    $line = (Get-Date -Format 'HH:mm:ss') + ' ' + $msg
    Add-Content -Path $logFile -Value $line -Encoding UTF8
    Write-Host $line
}

$variants = @(
    @{ Id='php8.2.37-x64-ts';  Branch='8.2'; Ver='8.2.37'; Vs='vs16'; Arch='x64'; Ts='ts'  },
    @{ Id='php8.2.37-x64-nts'; Branch='8.2'; Ver='8.2.37'; Vs='vs16'; Arch='x64'; Ts='nts' },
    @{ Id='php8.2.37-x86-ts';  Branch='8.2'; Ver='8.2.37'; Vs='vs16'; Arch='x86'; Ts='ts'  },
    @{ Id='php8.2.37-x86-nts'; Branch='8.2'; Ver='8.2.37'; Vs='vs16'; Arch='x86'; Ts='nts' },
    @{ Id='php8.3.38-x64-ts';  Branch='8.3'; Ver='8.3.38'; Vs='vs16'; Arch='x64'; Ts='ts'  },
    @{ Id='php8.3.38-x64-nts'; Branch='8.3'; Ver='8.3.38'; Vs='vs16'; Arch='x64'; Ts='nts' },
    @{ Id='php8.3.38-x86-ts';  Branch='8.3'; Ver='8.3.38'; Vs='vs16'; Arch='x86'; Ts='ts'  },
    @{ Id='php8.3.38-x86-nts'; Branch='8.3'; Ver='8.3.38'; Vs='vs16'; Arch='x86'; Ts='nts' },
    @{ Id='php8.4.29-x64-ts';  Branch='8.4'; Ver='8.4.29'; Vs='vs17'; Arch='x64'; Ts='ts'  },
    @{ Id='php8.4.29-x64-nts'; Branch='8.4'; Ver='8.4.29'; Vs='vs17'; Arch='x64'; Ts='nts' },
    @{ Id='php8.4.29-x86-ts';  Branch='8.4'; Ver='8.4.29'; Vs='vs17'; Arch='x86'; Ts='ts'  },
    @{ Id='php8.4.29-x86-nts'; Branch='8.4'; Ver='8.4.29'; Vs='vs17'; Arch='x86'; Ts='nts' },
    @{ Id='php8.5.14-x64-ts';  Branch='8.5'; Ver='8.5.14'; Vs='vs17'; Arch='x64'; Ts='ts'  },
    @{ Id='php8.5.14-x64-nts'; Branch='8.5'; Ver='8.5.14'; Vs='vs17'; Arch='x64'; Ts='nts' },
    @{ Id='php8.5.14-x86-ts';  Branch='8.5'; Ver='8.5.14'; Vs='vs17'; Arch='x86'; Ts='ts'  },
    @{ Id='php8.5.14-x86-nts'; Branch='8.5'; Ver='8.5.14'; Vs='vs17'; Arch='x86'; Ts='nts' },
    @{ Id='php8.6.1-x64-ts';   Branch='8.6'; Ver='8.6.1';  Vs='vs18'; Arch='x64'; Ts='ts'  },
    @{ Id='php8.6.1-x64-nts';  Branch='8.6'; Ver='8.6.1';  Vs='vs18'; Arch='x64'; Ts='nts' },
    @{ Id='php8.6.1-x86-ts';   Branch='8.6'; Ver='8.6.1';  Vs='vs18'; Arch='x86'; Ts='ts'  },
    @{ Id='php8.6.1-x86-nts';  Branch='8.6'; Ver='8.6.1';  Vs='vs18'; Arch='x86'; Ts='nts' }
)

$baseUrl = 'https://windows.php.net/downloads/releases/'

foreach ($v in $variants) {
    if ($Only -ne '' -and $v.Id -notlike "*$Only*") { continue }

    $id = $v.Id
    Write-Log "=== START $id ($($v.Ver) $($v.Vs) $($v.Arch) $($v.Ts)) ==="
    try {
        $vdir = Join-Path $variantsRoot $id
        if (Test-Path -LiteralPath $vdir) { Remove-Item -LiteralPath $vdir -Recurse -Force }
        $binDir = Join-Path $vdir 'bin'
        $devDir = Join-Path $vdir 'devel'
        $srcDir = Join-Path $vdir 'src'
        New-Item -ItemType Directory -Force -Path $binDir, $devDir, $srcDir | Out-Null

        $suffix = if ($v.Ts -eq 'ts') { '' } else { '-nts' }
        $binName = "php-$($v.Ver)$suffix-Win32-$($v.Vs)-$($v.Arch).zip"
        $devName = "php-devel-pack-$($v.Ver)$suffix-Win32-$($v.Vs)-$($v.Arch).zip"
        $binZip = Join-Path $downloads $binName
        $devZip = Join-Path $downloads $devName

        foreach ($pair in @(@($binZip, $binName), @($devZip, $devName))) {
            $zipDest = $pair[0]
            $zipName = $pair[1]
            $minSize = if ($zipName -like 'php-devel-pack-*') { 500000 } else { 20000000 }
            if ((Test-Path -LiteralPath $zipDest) -and ((Get-Item -LiteralPath $zipDest).Length -lt $minSize)) {
                Write-Log "remove broken partial $zipName"
                Remove-Item -LiteralPath $zipDest -Force
            }
            if (-not (Test-Path -LiteralPath $zipDest)) {
                Write-Log "download $zipName"
                $zipUrl = $baseUrl + $zipName
                & curl.exe -sS -L --retry 3 --connect-timeout 30 --speed-time 30 --speed-limit 1024 -m 600 -o $zipDest $zipUrl
                if ($LASTEXITCODE -ne 0) {
                    if (Test-Path -LiteralPath $zipDest) { Remove-Item -LiteralPath $zipDest -Force -ErrorAction SilentlyContinue }
                    throw "curl failed ($LASTEXITCODE) for $zipName"
                }
                if ((Get-Item -LiteralPath $zipDest).Length -lt $minSize) {
                    Remove-Item -LiteralPath $zipDest -Force -ErrorAction SilentlyContinue
                    throw "downloaded file is too small: $zipName"
                }
            }
        }

        & tar.exe -xf $binZip -C $binDir
        if ($LASTEXITCODE -ne 0) { throw "tar failed for $binName" }
        & tar.exe -xf $devZip -C $devDir
        if ($LASTEXITCODE -ne 0) { throw "tar failed for $devName" }

        $phpize = Get-ChildItem -LiteralPath $devDir -Recurse -Filter 'phpize.bat' | Select-Object -First 1
        if ($null -eq $phpize) { throw 'phpize.bat not found in devel pack' }
        $develRoot = $phpize.DirectoryName

        foreach ($f in @('comport.c', 'php_comport.h', 'config.w32', 'config.m4')) {
            Copy-Item -LiteralPath (Join-Path $Project $f) -Destination $srcDir -Force
        }

        $batLines = @(
            '@echo off',
            ('cd /d "' + $srcDir + '"'),
            'echo === PHPIZE ===',
            ('call "' + $develRoot + '\phpize.bat"'),
            'if errorlevel 1 exit /b 10',
            'echo === CONFIGURE ===',
            'call configure.bat --enable-comport=shared',
            'if errorlevel 1 exit /b 11',
            'echo === NMAKE ===',
            'nmake /NOLOGO',
            'if errorlevel 1 exit /b 12',
            'exit /b 0'
        )
        $buildBat = Join-Path $vdir 'build.bat'
        Set-Content -LiteralPath $buildBat -Value $batLines -Encoding Ascii

        # PHP's Windows loader accepts an extension linked with an older MSVC than the PHP core,
        # but rejects a newer one. Official builds: vs16 (8.2/8.3) core is MSVC 14.29, vs17
        # (8.4/8.5) core is 14.44, vs18 (8.6) core is 14.50+. So:
        #   vs16 -> v142 toolset (14.29), vs17/vs18 -> v143 toolset (14.44) from VS2022 Build Tools.
        $starter = if ($v.Arch -eq 'x64') {
            Join-Path $Base 'sdk2\phpsdk-vs17-x64.bat'
        } else {
            Join-Path $Base 'sdk2\phpsdk-vs17-x86.bat'
        }
        $starterArgs = ''
        if ($v.Vs -eq 'vs16') {
            $starterArgs = '-s 14.29'
        }
        $runnerLines = @(
            '@echo off',
            ('call "' + $starter + '" ' + $starterArgs + ' -t "' + $buildBat + '" > "' + (Join-Path $vdir 'build.log') + '" 2>&1'),
            'exit /b %ERRORLEVEL%'
        )
        $runnerBat = Join-Path $vdir 'run_build.bat'
        Set-Content -LiteralPath $runnerBat -Value $runnerLines -Encoding Ascii

        # Run cmd.exe directly (not Start-Process -Wait): PowerShell 5.1 -Wait waits for the whole
        # process tree, and cl.exe leaves MSVC telemetry vctip.exe alive, which would block forever.
        & cmd.exe /c $runnerBat
        $buildCode = $LASTEXITCODE
        $dll = Get-ChildItem -LiteralPath $srcDir -Recurse -Filter 'php_comport.dll' | Select-Object -First 1
        if ($buildCode -ne 0 -or $null -eq $dll) {
            $blog = Join-Path $vdir 'build.log'
            if (Test-Path -LiteralPath $blog) {
                Get-Content -LiteralPath $blog -Tail 25 | ForEach-Object { Write-Log ('  BUILD| ' + $_) }
            }
            throw "build failed code=$buildCode"
        }

        $sha = (Get-FileHash -LiteralPath $dll.FullName -Algorithm SHA256).Hash
        Write-Log "BUILT $id size=$($dll.Length) sha256=$sha"

        $extDir = Join-Path $binDir 'ext'
        Copy-Item -LiteralPath $dll.FullName -Destination (Join-Path $extDir 'php_comport.dll') -Force
        $assetName = "php_comport-0.4.1-php$($v.Branch)-$($v.Arch)-$($v.Ts).dll"
        Copy-Item -LiteralPath $dll.FullName -Destination (Join-Path $dllOut $assetName) -Force

        $runTests = Get-ChildItem -LiteralPath $devDir -Recurse -Filter 'run-tests.php' | Select-Object -First 1
        if ($null -eq $runTests) { throw 'run-tests.php not found in devel pack' }
        $phpExe = Join-Path $binDir 'php.exe'
        $testsDir = Join-Path $Project 'tests'
        Get-ChildItem -LiteralPath $testsDir -File | Where-Object { $_.Extension -in '.diff', '.out', '.exp', '.php', '.sh', '.log' } | Remove-Item -Force -ErrorAction SilentlyContinue

        $env:COMPORT_TEST_PORT_A = 'COM10'
        $env:COMPORT_TEST_PORT_B = 'COM11'
        $env:TEST_PHP_EXECUTABLE = $phpExe
        $testLog = Join-Path $vdir 'test.log'
        # Run through a .bat with redirection: PowerShell 5.1 turns native stderr (php prints an
        # SNMP MIB notice when no php.ini is loaded) into a terminating error when piped with 2>&1.
        # PHP 8.6's run-tests.php runs tests in parallel by default (workers = CPU count).
        # Tests 010-012 use the same COM port pair and must not run concurrently: force -j1.
        $jobsArg = ''
        $rtContent = Get-Content -LiteralPath $runTests.FullName -Raw
        if ($rtContent -match 'get_default_worker_count') {
            $jobsArg = '-j1 '
        }
        $testBat = Join-Path $vdir 'run_tests.bat'
        $testBatLines = @(
            '@echo off',
            ('"' + $phpExe + '" "' + $runTests.FullName + '" ' + $jobsArg + '-p "' + $phpExe + '" -q -d "extension_dir=' + $extDir + '" -d "extension=php_comport.dll" "' + $testsDir + '" > "' + $testLog + '" 2>&1'),
            'exit /b %ERRORLEVEL%'
        )
        Set-Content -LiteralPath $testBat -Value $testBatLines -Encoding Ascii
        & cmd.exe /c $testBat
        $testCode = $LASTEXITCODE
        $testOut = if (Test-Path -LiteralPath $testLog) { Get-Content -LiteralPath $testLog -Raw } else { '' }

        $pass = ([regex]::Matches($testOut, '(?:^|[\r\n])PASS ')).Count
        $fail = ([regex]::Matches($testOut, '(?:^|[\r\n])FAIL ')).Count
        $skip = ([regex]::Matches($testOut, '(?:^|[\r\n])SKIP ')).Count
        Write-Log "TESTS $id code=$testCode PASS=$pass FAIL=$fail SKIP=$skip"
        if ($fail -gt 0) {
            $diffs = Get-ChildItem -LiteralPath $testsDir -File | Where-Object { $_.Extension -in '.diff', '.out', '.exp' }
            foreach ($d in $diffs) {
                Write-Log "---- $($d.Name) ----"
                Get-Content -LiteralPath $d.FullName | ForEach-Object { Write-Log $_ }
            }
        }
    } catch {
        Write-Log "ERROR $id $($_.Exception.Message)"
    }
}

Write-Log '=== MATRIX DONE ==='
