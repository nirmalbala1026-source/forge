const fs = require('fs');
const path = require('path');

// Read the navigation from index.html
const indexPath = 'c:/Nirmal Bala/Forge MAMEEE!!!!!/fmcg_intel/web/index.html';
const indexContent = fs.readFileSync(indexPath, 'utf-8');

// Extract navigation section
const navMatch = indexContent.match(/<!-- SideNavBar -->(.+?)<!-- Main Canvas -->/s);
if (!navMatch) {
    console.error('Could not find navigation in index.html');
    process.exit(1);
}

const navigation = navMatch[0];

// Files to update with their active states
const files = {
    'ai-copilot.html': { active: 'intelligence' },
    'trend-radar.html': { active: 'analytics' },
    'competitor-lens.html': { active: 'competitor' },
    'consumer-segments.html': { active: 'consumers' },
    'festival-intel.html': { active: 'innovation' }
};

const activeClass = 'text-[#F2F2F2] border-l-2 border-[#FF6B2B] bg-[#1C1C1F]';
const inactiveClass = 'text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F]';

Object.keys(files).forEach(file => {
    const filePath = `c:/Nirmal Bala/Forge MAMEEE!!!!!/fmcg_intel/web/${file}`;
    let content = fs.readFileSync(filePath, 'utf-8');
    
    // Replace navigation
    content = content.replace(/<!-- SideNavBar -->.+?(?=<!-- Main Canvas -->|<main class=")/s, navigation);
    
    // Update active states based on current page
    const active = files[file].active;
    
    // Dashboard
    content = content.replace(
        new RegExp(`href="index\.html"[^>]*class="[^"]*${active === 'dashboard' ? inactiveClass : activeClass}[^"]*"`),
        `href="index.html" class="flex items-center space-x-md ${active === 'dashboard' ? activeClass : inactiveClass} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out"`
    );
    
    // Intelligence
    content = content.replace(
        new RegExp(`href="ai-copilot\.html"[^>]*class="[^"]*${active === 'intelligence' ? inactiveClass : activeClass}[^"]*"`),
        `href="ai-copilot.html" class="flex items-center space-x-md ${active === 'intelligence' ? activeClass : inactiveClass} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out"`
    );
    
    // Consumers
    content = content.replace(
        new RegExp(`href="consumer-segments\.html"[^>]*class="[^"]*${active === 'consumers' ? inactiveClass : activeClass}[^"]*"`),
        `href="consumer-segments.html" class="flex items-center space-x-md ${active === 'consumers' ? activeClass : inactiveClass} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out"`
    );
    
    // Innovation
    content = content.replace(
        new RegExp(`href="festival-intel\.html"[^>]*class="[^"]*${active === 'innovation' ? inactiveClass : activeClass}[^"]*"`),
        `href="festival-intel.html" class="flex items-center space-x-md ${active === 'innovation' ? activeClass : inactiveClass} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out"`
    );
    
    // Analytics
    content = content.replace(
        new RegExp(`href="trend-radar\.html"[^>]*class="[^"]*${active === 'analytics' ? inactiveClass : activeClass}[^"]*"`),
        `href="trend-radar.html" class="flex items-center space-x-md ${active === 'analytics' ? activeClass : inactiveClass} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out"`
    );
    
    // Competitor
    content = content.replace(
        new RegExp(`href="competitor-lens\.html"[^>]*class="[^"]*${active === 'competitor' ? inactiveClass : activeClass}[^"]*"`),
        `href="competitor-lens.html" class="flex items-center space-x-md ${active === 'competitor' ? activeClass : inactiveClass} font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out"`
    );
    
    fs.writeFileSync(filePath, content);
    console.log(`Updated ${file}`);
});

console.log('\nAll files updated with navigation!');
