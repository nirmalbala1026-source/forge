const fs = require('fs');
const path = require('path');

const pages = [
  'index.html',
  'ai-copilot.html',
  'trend-radar.html',
  'competitor-lens.html',
  'consumer-segments.html',
  'festival-intel.html'
];

// Modal and panel HTML to add before </body>
const modalHTML = `
<!-- Support Modal -->
<div id="support-modal" class="fixed inset-0 bg-black/50 z-50 hidden flex items-center justify-center">
  <div class="bg-[#141416] border border-[#2A2A2F] rounded-lg p-6 w-full max-w-md mx-4">
    <h2 class="text-xl font-bold text-on-surface mb-4 flex items-center gap-2">
      <span class="material-symbols-outlined text-primary">help</span>
      Support
    </h2>
    <div class="space-y-4">
      <div class="p-4 bg-surface rounded border border-[#2A2A2F]">
        <p class="text-sm text-[#888896] mb-2">Documentation</p>
        <a href="#" class="text-primary hover:underline">View API Documentation</a>
      </div>
      <div class="p-4 bg-surface rounded border border-[#2A2A2F]">
        <p class="text-sm text-[#888896] mb-2">Contact</p>
        <p class="text-on-surface">support@forgeai.com</p>
      </div>
      <div class="p-4 bg-surface rounded border border-[#2A2A2F]">
        <p class="text-sm text-[#888896] mb-2">Version</p>
        <p class="text-on-surface">Forge AI v1.0.0</p>
      </div>
    </div>
    <button onclick="closeSupportModal()" class="mt-6 w-full py-2 bg-primary-container text-on-primary rounded hover:opacity-90 transition-opacity">Close</button>
  </div>
</div>

<!-- Account Modal -->
<div id="account-modal" class="fixed inset-0 bg-black/50 z-50 hidden flex items-center justify-center">
  <div class="bg-[#141416] border border-[#2A2A2F] rounded-lg p-6 w-full max-w-md mx-4">
    <h2 class="text-xl font-bold text-on-surface mb-4 flex items-center gap-2">
      <span class="material-symbols-outlined text-primary">person</span>
      Account
    </h2>
    <div class="flex items-center gap-4 mb-6">
      <div class="w-16 h-16 rounded-full bg-surface-container-high border border-[#2A2A2F] overflow-hidden">
        <img alt="User Profile" class="w-full h-full object-cover" src="https://lh3.googleusercontent.com/aida-public/AB6AXuDc9sKPOBoJj9raabCRjyhwRYm-Oi966W7Y4JUlWR6H5dVnSXckXzLGEGwxViklfDrVz7uo1jEsgqy7cdX42G5vcnbkOU1zCWbQaCaXG_pxQ0wb0nJk_4IYB1mIAr3A3Rf4_gYqPlArzPzjQJTuP0Qq3EDqEUtiOvLEQJHq2mrlR9lbyDHw48zKVZ8Crg8d0sop-k-TkJVh8MW9BZj1-1Q9eg21jPwalOFf88QRlsUOgLUcJm3s7xGFW6_pJBdytxULhsNdqoHEJRs"/>
      </div>
      <div>
        <p class="text-on-surface font-medium">Admin User</p>
        <p class="text-sm text-[#888896]">admin@forgeai.com</p>
      </div>
    </div>
    <div class="space-y-2">
      <button class="w-full py-2 px-4 bg-[#2A2A2F] text-on-surface rounded hover:bg-[#3A3A3F] transition-colors text-left flex items-center gap-2">
        <span class="material-symbols-outlined text-sm">edit</span>Edit Profile
      </button>
      <button class="w-full py-2 px-4 bg-[#2A2A2F] text-on-surface rounded hover:bg-[#3A3A3F] transition-colors text-left flex items-center gap-2">
        <span class="material-symbols-outlined text-sm">key</span>Change Password
      </button>
      <button class="w-full py-2 px-4 bg-[#2A2A2F] text-on-surface rounded hover:bg-[#3A3A3F] transition-colors text-left flex items-center gap-2">
        <span class="material-symbols-outlined text-sm">logout</span>Logout
      </button>
    </div>
    <button onclick="closeAccountModal()" class="mt-6 w-full py-2 bg-primary-container text-on-primary rounded hover:opacity-90 transition-opacity">Close</button>
  </div>
</div>

<!-- Notifications Panel -->
<div id="notifications-panel" class="fixed top-[48px] right-4 w-80 bg-[#141416] border border-[#2A2A2F] rounded-lg shadow-xl z-50 hidden">
  <div class="p-4 border-b border-[#2A2A2F] flex justify-between items-center">
    <h3 class="font-semibold text-on-surface">Notifications</h3>
    <button onclick="closeNotifications()" class="text-[#888896] hover:text-on-surface"><span class="material-symbols-outlined">close</span></button>
  </div>
  <div class="p-4 space-y-3 max-h-96 overflow-y-auto">
    <div class="p-3 bg-surface rounded border border-[#2A2A2F]">
      <p class="text-sm text-on-surface">New forecast data available</p>
      <p class="text-xs text-[#888896]">2 minutes ago</p>
    </div>
    <div class="p-3 bg-surface rounded border border-[#2A2A2F]">
      <p class="text-sm text-on-surface">Anomaly detected in SKU-4521</p>
      <p class="text-xs text-[#888896]">15 minutes ago</p>
    </div>
    <div class="p-3 bg-surface rounded border border-[#2A2A2F]">
      <p class="text-sm text-on-surface">System backup completed</p>
      <p class="text-xs text-[#888896]">1 hour ago</p>
    </div>
  </div>
</div>

<!-- Grid Menu -->
<div id="grid-menu" class="fixed top-[48px] right-4 w-64 bg-[#141416] border border-[#2A2A2F] rounded-lg shadow-xl z-50 hidden">
  <div class="p-4 grid grid-cols-3 gap-2">
    <a href="index.html" class="flex flex-col items-center p-3 rounded hover:bg-[#2A2A2F] transition-colors">
      <span class="material-symbols-outlined text-primary mb-1">dashboard</span>
      <span class="text-xs text-on-surface">Dashboard</span>
    </a>
    <a href="ai-copilot.html" class="flex flex-col items-center p-3 rounded hover:bg-[#2A2A2F] transition-colors">
      <span class="material-symbols-outlined text-primary mb-1">psychology</span>
      <span class="text-xs text-on-surface">AI Copilot</span>
    </a>
    <a href="trend-radar.html" class="flex flex-col items-center p-3 rounded hover:bg-[#2A2A2F] transition-colors">
      <span class="material-symbols-outlined text-primary mb-1">insights</span>
      <span class="text-xs text-on-surface">Trends</span>
    </a>
    <a href="consumer-segments.html" class="flex flex-col items-center p-3 rounded hover:bg-[#2A2A2F] transition-colors">
      <span class="material-symbols-outlined text-primary mb-1">groups</span>
      <span class="text-xs text-on-surface">Consumers</span>
    </a>
    <a href="competitor-lens.html" class="flex flex-col items-center p-3 rounded hover:bg-[#2A2A2F] transition-colors">
      <span class="material-symbols-outlined text-primary mb-1">visibility</span>
      <span class="text-xs text-on-surface">Competitor</span>
    </a>
    <a href="festival-intel.html" class="flex flex-col items-center p-3 rounded hover:bg-[#2A2A2F] transition-colors">
      <span class="material-symbols-outlined text-primary mb-1">lightbulb</span>
      <span class="text-xs text-on-surface">Innovation</span>
    </a>
  </div>
</div>
`;

// JavaScript functions to add
const jsFunctions = `
// Modal Functions
function showSupportModal() {
  document.getElementById('support-modal').classList.remove('hidden');
}
function closeSupportModal() {
  document.getElementById('support-modal').classList.add('hidden');
}
function showAccountModal() {
  document.getElementById('account-modal').classList.remove('hidden');
}
function closeAccountModal() {
  document.getElementById('account-modal').classList.add('hidden');
}
function showNotifications() {
  const panel = document.getElementById('notifications-panel');
  panel.classList.toggle('hidden');
  document.getElementById('grid-menu')?.classList.add('hidden');
}
function closeNotifications() {
  document.getElementById('notifications-panel').classList.add('hidden');
}
function showGridMenu() {
  const menu = document.getElementById('grid-menu');
  menu.classList.toggle('hidden');
  document.getElementById('notifications-panel')?.classList.add('hidden');
}
function showAccountMenu() {
  showAccountModal();
}

// Close modals when clicking outside
window.onclick = function(event) {
  if (event.target.id === 'support-modal') closeSupportModal();
  if (event.target.id === 'account-modal') closeAccountModal();
}

// Close panels when clicking outside
window.addEventListener('click', function(e) {
  if (!e.target.closest('#notifications-panel') && !e.target.closest('[onclick*="showNotifications"]')) {
    const panel = document.getElementById('notifications-panel');
    if (panel) panel.classList.add('hidden');
  }
  if (!e.target.closest('#grid-menu') && !e.target.closest('[onclick*="showGridMenu"]')) {
    const menu = document.getElementById('grid-menu');
    if (menu) menu.classList.add('hidden');
  }
});
`;

pages.forEach(page => {
  const filePath = `c:/Nirmal Bala/Forge MAMEEE!!!!!/fmcg_intel/web/${page}`;
  let content = fs.readFileSync(filePath, 'utf-8');
  
  // Fix Settings link
  content = content.replace(
    /<a class="flex items-center space-x-md[^"]*" href="#">\s*<span class="material-symbols-outlined">settings<\/span>\s*<span>Settings<\/span>\s*<\/a>/,
    '<a class="flex items-center space-x-md text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F] font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="settings.html"><span class="material-symbols-outlined">settings</span><span>Settings</span></a>'
  );
  
  // Fix Support link
  content = content.replace(
    /<a class="flex items-center space-x-md[^"]*" href="#">\s*<span class="material-symbols-outlined">help<\/span>\s*<span>Support<\/span>\s*<\/a>/,
    '<a class="flex items-center space-x-md text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F] font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="#" onclick="showSupportModal(); return false;"><span class="material-symbols-outlined">help</span><span>Support</span></a>'
  );
  
  // Fix Account link
  content = content.replace(
    /<a class="flex items-center space-x-md[^"]*" href="#">\s*<span class="material-symbols-outlined">person<\/span>\s*<span>Account<\/span>\s*<\/a>/,
    '<a class="flex items-center space-x-md text-[#888896] hover:text-[#F2F2F2] hover:bg-[#1C1C1F] font-inter text-sm tracking-tight font-medium px-4 py-2 transition-all duration-150 ease-out" href="#" onclick="showAccountModal(); return false;"><span class="material-symbols-outlined">person</span><span>Account</span></a>'
  );
  
  // Fix top-right buttons - add onclick handlers
  // Grid view button
  content = content.replace(
    /<button class="hover:text-primary-container transition-colors"><span class="material-symbols-outlined">grid_view<\/span><\/button>/,
    '<button class="hover:text-primary-container transition-colors" onclick="showGridMenu()" title="Apps"><span class="material-symbols-outlined">grid_view</span></button>'
  );
  
  // Notifications button - check if it exists first
  if (content.includes('<span class="material-symbols-outlined">notifications</span>')) {
    content = content.replace(
      /<button class="hover:text-primary-container transition-colors"><span class="material-symbols-outlined">notifications<\/span><\/button>/,
      '<button class="hover:text-primary-container transition-colors" onclick="showNotifications()" title="Notifications"><span class="material-symbols-outlined">notifications</span></button>'
    );
  } else {
    // Add notifications button before grid_view button if not present
    content = content.replace(
      /(<button class="hover:text-primary-container transition-colors" onclick="showGridMenu)[^>]*>/,
      '<button class="hover:text-primary-container transition-colors" onclick="showNotifications()" title="Notifications"><span class="material-symbols-outlined">notifications</span></button>$1'
    );
  }
  
  // Add cursor-pointer to profile image
  content = content.replace(
    /<div class="w-8 h-8 rounded-full bg-surface-container-high border border-\[#2A2A2F\] overflow-hidden ml-sm">/,
    '<div class="w-8 h-8 rounded-full bg-surface-container-high border border-[#2A2A2F] overflow-hidden ml-sm cursor-pointer" onclick="showAccountModal()">'
  );
  
  // Add modals and panels before </body> if not already present
  if (!content.includes('support-modal')) {
    content = content.replace('</body>', modalHTML + '\n<script>' + jsFunctions + '</script>\n</body>');
  }
  
  fs.writeFileSync(filePath, content);
  console.log(`Fixed ${page}`);
});

console.log('\nAll buttons fixed!');
