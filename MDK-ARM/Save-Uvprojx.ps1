<#
.SYNOPSIS
  保存 .uvprojx XML 文件而不添加 UTF-8 BOM（避免 Keil MDK 报 "Cannot read project file"）

.DESCRIPTION
  PowerShell 的 XmlDocument.Save() 会自动写入 UTF-8 BOM（EF BB BF），
  Keil MDK (uVision) 的 XML 解析器不支持 BOM，导致无法打开项目文件。
  此函数使用无 BOM 的 UTF-8 编码保存，确保 Keil 兼容。

.PARAMETER Path
  目标 .uvprojx 文件路径

.PARAMETER XmlDoc
  要保存的 XmlDocument 对象

.EXAMPLE
  Save-Uvprojx -Path "MDK-ARM\Modbus IR Controler.uvprojx" -XmlDoc $xml
#>

function Save-Uvprojx {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,
        [Parameter(Mandatory = $true)]
        [System.Xml.XmlDocument]$XmlDoc
    )

    # 使用无 BOM 的 UTF-8 编码保存
    $utf8NoBom = [System.Text.UTF8Encoding]::new($false)
    $sw = [System.IO.StreamWriter]::new($Path, $false, $utf8NoBom)
    try {
        $XmlDoc.Save($sw)
    }
    finally {
        $sw.Close()
    }

    # 验证：确认没有 BOM
    $bytes = [System.IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
        Write-Error "ERROR: BOM still present after Save-Uvprojx! Removing..."
        [System.IO.File]::WriteAllBytes($Path, $bytes[3..($bytes.Length-1)])
    }
    else {
        Write-Output "OK: $Path saved without BOM"
    }
}

# 如果直接运行此脚本（而非 dot-source），扫描并修复所有 .uvprojx 文件
if ($MyInvocation.InvocationName -ne '.') {
    Write-Output "=== Scanning MDK-ARM directory for uvprojx files with BOM ==="
    $root = Split-Path -Parent $PSScriptRoot
    Get-ChildItem -Path (Join-Path $root "MDK-ARM") -Filter "*.uvprojx" | ForEach-Object {
        $bytes = [System.IO.File]::ReadAllBytes($_.FullName)
        if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
            [System.IO.File]::WriteAllBytes($_.FullName, $bytes[3..($bytes.Length-1)])
            Write-Output ("  FIXED: " + $_.Name + " (BOM removed)")
        } else {
            Write-Output ("  OK: " + $_.Name + " (no BOM)")
        }
    }
    Write-Output "=== Done ==="
}
