# Update navigation in all HTML files
$pages = @{
    'index.html' = @{
        'title' = 'Command Center'
        'icon' = 'dashboard'
        'nav' = 'dashboard'
    }
    'trend-radar.html' = @{
        'title' = 'Trend Radar'
        'icon' = 'trending_up'
        'nav' = 'analytics'
    }
    'ai-copilot.html' = @{
        'title' = 'AI Copilot'
        'icon' = 'smart_toy'
        'nav' = 'intelligence'
    }
    'competitor-lens.html' = @{
        'title' = 'Competitor Lens'
        'icon' = 'visibility'
        'nav' = 'intelligence'
    }
    'consumer-segments.html' = @{
        'title' = 'Consumer Segments'
        'icon' = 'groups'
        'nav' = 'consumers'
    }
    'festival-intel.html' = @{
        'title' = 'Festival Intel'
        'icon' = 'celebration'
        'nav' = 'innovation'
    }
}

$navTemplate = @'
<!-- SideNavBar -->
<nav class="fixed left-0 top-0 h-full w-[220px] border-r border-[#2A2A2F] bg-[#141416] flex flex-col py-4 z-50">
<div class="px-md mb-xl flex items-center space-x-sm">
<a href="index.html" class="text-xl font-black tracking-tighter text-[#FF6B2B] uppercase hover:opacity-80 transition-opacity">Forge</a>
</div>
<div class="px-md mb-lg">
<button class="w-full bg-[#FF6B2B] text-[#0D0D0F] font-body-sm font-medium py-2 px-4 rounded hover:bg-primary transition-colors duration-150 ease-out flex items-center justify-center space-x-sm">
<span class="material-symbols-outlined text-[18px]">add</span>
<span>New Analysis</span>
</button>
</div>
<div class="flex-1 overflow-y-auto">
<ul class="space-y-xs">
<li>
<a class="flex items-center space-x-md {0} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="index.html">
<span class="material-symbols-outlined">dashboard</span>
<span>Dashboard</span>
</a>
</li>
<li>
<a class="flex items-center space-x-md {1} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="ai-copilot.html">
<span class="material-symbols-outlined">psychology</span>
<span>Intelligence</span>
</a>
</li>
<li>
<a class="flex items-center space-x-md {2} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="consumer-segments.html">
<span class="material-symbols-outlined">groups</span>
<span>Consumers</span>
</a>
</li>
<li>
<a class="flex items-center space-x-md {3} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="festival-intel.html">
<span class="material-symbols-outlined">lightbulb</span>
<span>Innovation</span>
</a>
</li>
<li>
<a class="flex items-center space-x-md {4} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="trend-radar.html">
<span class="material-symbols-outlined">insights</span>
<span>Analytics</span>
</a>
</li>
<li class="border-t border-[#2A2A2F] pt-xs mt-xs">
<span class="px-4 py-1 text-[10px] font-label-caps text-[#888896] uppercase tracking-wider">Tools</span>
</li>
<li>
<a class="flex items-center space-x-md {5} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="competitor-lens.html">
<span class="material-symbols-outlined">visibility</span>
<span>Competitor Lens</span>
</a>
</li>
<li class="mt-auto">
<a class="flex items-center space-x-md text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F] font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="#">
<span class="material-symbols-outlined">settings</span>
<span>Settings</span>
</a>
</li>
</ul>
</div>
<div class="mt-auto border-t border-[#2A2A2F] pt-sm">
<ul class="space-y-xs">
<li>
<a class="flex items-center space-x-md text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F] font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="#">
<span class="material-symbols-outlined">help</span>
<span>Support</span>
</a>
</li>
<li>
<a class="flex items-center space-x-md text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F] font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="#">
<span class="material-symbols-outlined">person</span>
<span>Account</span>
</a>
</li>
</ul>
</div>
</nav>
'@

$activeClass = 'text-[#F2F2F2] border-l-2 border-[#FF6B2B] bg-[#1C1C1F]'
$inactiveClass = 'text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F]'

foreach ($file in $pages.Keys) {
    $path = "c:\Nirmal Bala\Forge MAMEEE!!!!!\fmcg_intel\web\$file"
    if (Test-Path $path) {
        $content = Get-Content $path -Raw
        $currentPage = $pages[$file]
        
        # Determine active states
        $dashboardActive = if ($currentPage.nav -eq 'dashboard') { $activeClass } else { $inactiveClass }
        $intelligenceActive = if ($currentPage.nav -eq 'intelligence') { $activeClass } else { $inactiveClass }
        $consumersActive = if ($currentPage.nav -eq 'consumers') { $activeClass } else { $inactiveClass }
        $innovationActive = if ($currentPage.nav -eq 'innovation') { $activeClass } else { $inactiveClass }
        $analyticsActive = if ($currentPage.nav -eq 'analytics') { $activeClass } else { $inactiveClass }
        $competitorActive = if ($currentPage.nav -eq 'competitor') { $activeClass } else { $inactiveClass }
        
        # Create new navigation
        $newNav = $navTemplate -f $dashboardActive, $intelligenceActive, $consumersActive, $innovationActive, $analyticsActive, $competitorActive
        
        # Replace old navigation section
        $pattern = '<!-- SideNavBar -->.*?(?=<main class="ml-\[220px\]|<div class="flex-1 flex flex-col">)'
        if ($content -match $pattern) {
            $content = [regex]::Replace($content, $pattern, $newNav, [System.Text.RegularExpressions.RegexOptions]::Singleline)
        }
        
        # Update title
        $content = $content -replace '<title>.*?</title>', "<title>Forge AI - $($currentPage.title)</title>"
        
        Set-Content $path -Value $content -NoNewline
        Write-Host "Updated $file" -ForegroundColor Green
    }
}

Write-Host "`nNavigation update complete!" -ForegroundColor Cyan
