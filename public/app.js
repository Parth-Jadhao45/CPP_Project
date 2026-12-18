/* ============================================================================
   NexusEMS Frontend Application — Connected to C++17 REST API (localhost:8080)
   ============================================================================ */

(() => {
  'use strict';

  const SESSION_KEY = 'ems_session_v1';
  const API_BASE = (window.location.protocol === 'file:' ||
    (window.location.hostname && window.location.port !== '8080'))
    ? 'http://localhost:8080'
    : '';

  // Application State
  const state = {
    selectedLoginRole: 'Head',
    session: null,       // { user, permissions }
    dashboard: null,     // response from GET /api/dashboard
    dirFilterRole: 'All',
    dirSearchQuery: '',
    pendingDeleteUser: null,
    showManagerDirectTaskForm: false,
    activeWorkspace: 'dashboard',
    activityLogs: [],
    logsSearchQuery: '',
    logsLoading: false
  };

  // DOM References (populated on DOMContentLoaded)
  const el = {};

  function cacheDomElements() {
    el.loginView = document.getElementById('login-view');
    el.appView = document.getElementById('app-view');
    el.loginForm = document.getElementById('login-form');
    el.loginEmail = document.getElementById('login-email');
    el.loginPassword = document.getElementById('login-password');
    el.loginError = document.getElementById('login-error');
    el.togglePasswordBtn = document.getElementById('toggle-password-btn');
    el.eyeOpenIcon = document.getElementById('eye-open-icon');
    el.eyeClosedIcon = document.getElementById('eye-closed-icon');

    el.sidebar = document.getElementById('sidebar');
    el.sidebarBackdrop = document.getElementById('sidebar-backdrop');
    el.openSidebarBtn = document.getElementById('open-sidebar-btn');
    el.closeSidebarBtn = document.getElementById('close-sidebar-btn');
    el.sidebarAvatar = document.getElementById('sidebar-avatar');
    el.sidebarUserName = document.getElementById('sidebar-user-name');
    el.sidebarUserMeta = document.getElementById('sidebar-user-meta');
    el.sidebarUserId = document.getElementById('sidebar-user-id');
    el.sidebarRoleBadge = document.getElementById('sidebar-role-badge');
    el.navDirectoryLabel = document.getElementById('nav-directory-label');
    el.navTasksLabel = document.getElementById('nav-tasks-label');
    el.navOverviewLink = document.getElementById('nav-overview-link');
    el.navActivityLogsBtn = document.getElementById('nav-activity-logs-btn');
    el.signoutBtn = document.getElementById('signout-btn');

    el.portalTitle = document.getElementById('portal-title');
    el.portalSubtitle = document.getElementById('portal-subtitle');
    el.rbacPolicyText = document.getElementById('rbac-policy-text');
    el.refreshBtn = document.getElementById('refresh-btn');
    el.headerAddUserBtn = document.getElementById('header-add-user-btn');
    el.headerAddUserLabel = document.getElementById('header-add-user-label');

    el.kpiStrip = document.getElementById('kpi-strip');
    el.dashboardWorkspace = document.getElementById('dashboard-workspace');
    el.activityLogsPanel = document.getElementById('activity-logs-panel');
    el.directoryPanel = document.getElementById('directory-panel');
    el.tasksPanel = document.getElementById('tasks-panel');

    el.addUserModal = document.getElementById('add-user-modal');
    el.addModalTitle = document.getElementById('add-modal-title');
    el.addModalSubtitle = document.getElementById('add-modal-subtitle');
    el.addUserForm = document.getElementById('add-user-form');
    el.addName = document.getElementById('add-name');
    el.addRole = document.getElementById('add-role');
    el.addEmail = document.getElementById('add-email');
    el.addPassword = document.getElementById('add-password');
    el.addDepartment = document.getElementById('add-department');
    el.addDesignation = document.getElementById('add-designation');
    el.addSalary = document.getElementById('add-salary');
    el.closeAddModalBtn = document.getElementById('close-add-modal-btn');
    el.cancelAddModalBtn = document.getElementById('cancel-add-modal-btn');

    el.confirmDeleteModal = document.getElementById('confirm-delete-modal');
    el.confirmDeleteText = document.getElementById('confirm-delete-text');
    el.cancelDeleteBtn = document.getElementById('cancel-delete-btn');
    el.confirmDeleteBtn = document.getElementById('confirm-delete-btn');

    el.toastContainer = document.getElementById('toast-container');
  }

  function readStoredSession() {
    try {
      const raw = sessionStorage.getItem(SESSION_KEY);
      return raw ? JSON.parse(raw) : null;
    } catch (_) {
      return null;
    }
  }

  function writeStoredSession(sessionObj) {
    try {
      sessionStorage.setItem(SESSION_KEY, JSON.stringify(sessionObj));
    } catch (_) {
      // Ignore storage errors in restricted browser modes
    }
  }

  function removeStoredSession() {
    try {
      sessionStorage.removeItem(SESSION_KEY);
    } catch (_) {
      // Ignore storage errors
    }
  }

  // ==========================================================================
  // Utility Helpers
  // ==========================================================================

  function escapeHtml(str) {
    if (str === null || str === undefined) return '';
    return String(str)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  }

  function formatCurrency(val) {
    const num = Number(val || 0);
    return '₹' + num.toLocaleString('en-IN', { minimumFractionDigits: 0, maximumFractionDigits: 0 });
  }

  function getInitials(name) {
    const parts = String(name || 'U').trim().split(/\s+/);
    if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
    return (parts[0][0] + parts[parts.length - 1][0]).toUpperCase();
  }

  function showToast(message, type = 'success') {
    const colors = {
      success: 'bg-emerald-900 text-white border-emerald-700',
      error: 'bg-red-900 text-white border-red-700',
      info: 'bg-tealPrimary text-white border-tealHover'
    };
    const icons = {
      success: '<svg class="w-4 h-4 text-emerald-300 shrink-0" fill="none" stroke="currentColor" stroke-width="2.5" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M5 13l4 4L19 7"/></svg>',
      error: '<svg class="w-4 h-4 text-red-300 shrink-0" fill="none" stroke="currentColor" stroke-width="2.5" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M12 8v4m0 4h.01M21 12a9 9 0 11-18 0 9 9 0 0118 0z"/></svg>',
      info: '<svg class="w-4 h-4 text-emerald-200 shrink-0" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M13 16h-1v-4h-1m1-4h.01M21 12a9 9 0 11-18 0 9 9 0 0118 0z"/></svg>'
    };

    const toast = document.createElement('div');
    toast.className = `ems-toast pointer-events-auto flex items-start gap-2.5 px-4 py-3 rounded-xl border shadow-lg text-xs font-medium ${colors[type] || colors.info}`;
    toast.innerHTML = `${icons[type] || icons.info}<span class="leading-relaxed">${escapeHtml(message)}</span>`;
    el.toastContainer.appendChild(toast);

    setTimeout(() => {
      toast.style.opacity = '0';
      toast.style.transform = 'translateX(14px)';
      toast.style.transition = 'all 0.2s ease';
      setTimeout(() => toast.remove(), 220);
    }, 3800);
  }

  async function apiRequest(url, options = {}) {
    const fetchOpts = {
      method: options.method || 'GET',
      headers: { 'Content-Type': 'application/json' }
    };
    if (options.body !== undefined) {
      fetchOpts.body = JSON.stringify(options.body);
    }

    const res = await fetch(`${API_BASE}${url}`, fetchOpts);
    let data = {};
    try {
      data = await res.json();
    } catch (_) {
      data = { success: false, error: `Invalid server response (${res.status})` };
    }

    if (!res.ok || data.success === false) {
      throw new Error(data.error || `Request failed (${res.status})`);
    }
    return data;
  }

  function getStatusBadge(status, roleView = 'Default') {
    if (status === 'Verified Done') {
      const label = roleView === 'Head' ? 'Verified Done by Manager' : 'Verified Done';
      return `<span class="inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-[#DCFCE7] text-[#14532D] border border-emerald-200">
        <svg class="w-3 h-3" fill="none" stroke="currentColor" stroke-width="2.5" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M5 13l4 4L19 7"/></svg>
        ${escapeHtml(label)}
      </span>`;
    }
    if (status === 'Submitted by Employee') {
      const label = roleView === 'Employee' ? 'Submitted for Manager Review' : 'Submitted by Employee';
      return `<span class="inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-[#FEF3C7] text-[#78350F] border border-amber-200">
        <span class="w-1.5 h-1.5 rounded-full bg-amber-600"></span>
        ${escapeHtml(label)}
      </span>`;
    }
    if (status === 'In Progress') {
      return `<span class="inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-[#FEF3C7] text-[#78350F] border border-amber-200">
        <span class="w-1.5 h-1.5 rounded-full bg-amber-500 animate-pulse"></span>
        In Progress
      </span>`;
    }
    if (status === 'Delegated') {
      return `<span class="inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-mintTint text-tealPrimary border border-borderSubtle">
        Delegated
      </span>`;
    }
    // Pending
    const pendingLabel = roleView === 'Head' ? 'In Manager Queue' : 'Pending';
    return `<span class="inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-slate-100 text-slate-700 border border-slate-200">
      ${escapeHtml(pendingLabel)}
    </span>`;
  }

  function getPriorityBadge(priority) {
    const p = String(priority || 'Medium');
    if (p === 'Critical') {
      return `<span class="px-2 py-0.5 rounded text-[10px] font-bold uppercase tracking-wider bg-red-100 text-red-800">Critical</span>`;
    }
    if (p === 'High') {
      return `<span class="px-2 py-0.5 rounded text-[10px] font-bold uppercase tracking-wider bg-amber-100 text-amber-800">High</span>`;
    }
    if (p === 'Low') {
      return `<span class="px-2 py-0.5 rounded text-[10px] font-bold uppercase tracking-wider bg-slate-100 text-slate-600">Low</span>`;
    }
    return `<span class="px-2 py-0.5 rounded text-[10px] font-bold uppercase tracking-wider bg-mintTint text-tealPrimary">Medium</span>`;
  }

  function getRoleBadge(role) {
    if (role === 'Head') {
      return `<span class="px-2 py-0.5 rounded-full text-[11px] font-semibold bg-tealPrimary text-white">Head</span>`;
    }
    if (role === 'Manager') {
      return `<span class="px-2 py-0.5 rounded-full text-[11px] font-semibold bg-mintTint text-tealPrimary border border-borderSubtle">Manager</span>`;
    }
    return `<span class="px-2 py-0.5 rounded-full text-[11px] font-semibold bg-slate-100 text-slate-700 border border-slate-200">Employee</span>`;
  }

  function renderEmptyTaskState(title, subtitle) {
    return `
      <div class="rounded-xl border border-dashed border-borderSubtle bg-alabaster/60 px-4 py-8 text-center">
        <div class="w-9 h-9 mx-auto mb-2.5 rounded-full bg-mintTint/70 text-tealPrimary flex items-center justify-center">
          <svg class="w-4 h-4" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M9 5H7a2 2 0 00-2 2v12a2 2 0 002 2h10a2 2 0 002-2V7a2 2 0 00-2-2h-2M9 5a2 2 0 002 2h2a2 2 0 002-2M9 5a2 2 0 012-2h2a2 2 0 012 2"/></svg>
        </div>
        <p class="text-xs font-semibold text-charcoal">${escapeHtml(title)}</p>
        <p class="text-[11px] text-neutral-500 mt-0.5">${escapeHtml(subtitle)}</p>
      </div>
    `;
  }

  // ==========================================================================
  // Login Portal Logic
  // ==========================================================================

  function selectLoginRole(role) {
    state.selectedLoginRole = role;

    document.querySelectorAll('.role-tab').forEach((btn) => {
      const isActive = btn.dataset.roleTab === role;
      btn.className = isActive
        ? 'role-tab px-3 py-2.5 rounded-lg text-sm font-semibold transition-all flex items-center justify-center gap-1.5 bg-tealPrimary text-white shadow-sm'
        : 'role-tab px-3 py-2.5 rounded-lg text-sm font-semibold transition-all flex items-center justify-center gap-1.5 text-neutral-600 hover:text-charcoal hover:bg-white/70';
    });

    el.loginEmail.value = '';
    el.loginPassword.value = '';
    el.loginError.classList.add('hidden');
  }

  async function performLogin(email, password, role) {
    const data = await apiRequest('/api/login', {
      method: 'POST',
      body: { email, password, role }
    });
    state.session = {
      user: data.user,
      permissions: data.permissions || []
    };
    state.dirFilterRole = 'All';
    state.dirSearchQuery = '';
    state.activeWorkspace = 'dashboard';
    state.activityLogs = [];
    state.logsSearchQuery = '';
    writeStoredSession(state.session);
    await loadDashboard();
    showAppView();
    showToast(`Signed in as ${data.user.name} (${data.user.role})`, 'success');
  }

  function showLoginView() {
    el.appView.classList.add('hidden');
    el.loginView.classList.remove('hidden');
    selectLoginRole(state.selectedLoginRole);
  }

  function showAppView() {
    el.loginView.classList.add('hidden');
    el.appView.classList.remove('hidden');
  }

  // ==========================================================================
  // Dashboard Loading & Shell Rendering
  // ==========================================================================

  async function loadDashboard() {
    if (!state.session || !state.session.user) {
      showLoginView();
      return;
    }
    const { role, id } = state.session.user;
    const data = await apiRequest(`/api/dashboard?role=${encodeURIComponent(role)}&userId=${encodeURIComponent(id)}`);
    state.dashboard = data;
    renderAll();
  }

  function renderAll() {
    const d = state.dashboard;
    if (!d || !d.currentUser) return;
    const user = d.currentUser;
    const role = user.role;

    // Sidebar Profile
    el.sidebarAvatar.textContent = getInitials(user.name);
    el.sidebarUserName.textContent = user.name;
    el.sidebarUserMeta.textContent = `${user.designation} · ${user.department}`;
    el.sidebarUserId.textContent = user.id;
    el.sidebarRoleBadge.textContent = role;

    // Header & Navigation Labels
    if (role === 'Head') {
      el.portalTitle.textContent = 'Executive Head Portal';
      el.portalSubtitle.textContent = 'Full workforce payroll visibility, organization controls, and live task tracking';
      el.rbacPolicyText.textContent = 'Head · Full Salary Access';
      el.navDirectoryLabel.textContent = 'Workforce & Payroll';
      el.navTasksLabel.textContent = 'Directives & Tracker';
      el.navActivityLogsBtn.classList.remove('hidden');
      el.headerAddUserBtn.classList.remove('hidden');
      el.headerAddUserLabel.textContent = 'Add Member';
    } else if (role === 'Manager') {
      el.portalTitle.textContent = 'Manager Operations Portal';
      el.portalSubtitle.textContent = `${user.department} Division · Delegate Head directives and verify team deliverables`;
      el.rbacPolicyText.textContent = 'Manager · Peer Salaries Masked';
      el.navDirectoryLabel.textContent = 'Org Directory';
      el.navTasksLabel.textContent = 'Delegation & Review';
      el.navActivityLogsBtn.classList.add('hidden');
      state.activeWorkspace = 'dashboard';
      el.headerAddUserBtn.classList.remove('hidden');
      el.headerAddUserLabel.textContent = 'Add Employee';
    } else {
      el.portalTitle.textContent = 'Employee Workspace';
      el.portalSubtitle.textContent = `${user.department} Team · Update progress and submit completed assignments`;
      el.rbacPolicyText.textContent = 'Employee · Peer View Only';
      el.navDirectoryLabel.textContent = 'Colleague Directory';
      el.navTasksLabel.textContent = 'My Assigned Tasks';
      el.navActivityLogsBtn.classList.add('hidden');
      state.activeWorkspace = 'dashboard';
      el.headerAddUserBtn.classList.add('hidden');
    }

    syncWorkspaceView();
    renderKPIs(d);
    renderDirectoryPanel(d);
    renderTasksPanel(d);
  }

  function getActionBadge(action) {
    const map = {
      'Login': 'bg-emerald-50 text-emerald-700 border-emerald-200',
      'Logout': 'bg-slate-100 text-slate-700 border-slate-200',
      'User Added': 'bg-mintTint text-tealPrimary border-borderSubtle',
      'User Deleted': 'bg-red-50 text-red-700 border-red-200',
      'Task Assigned': 'bg-amber-50 text-amber-800 border-amber-200',
      'Task Verified Done': 'bg-tealPrimary text-white border-tealPrimary'
    };
    const cls = map[action] || 'bg-neutral-100 text-neutral-700 border-neutral-200';
    return `<span class="inline-flex items-center px-2.5 py-0.5 rounded-full text-[11px] font-semibold border whitespace-nowrap ${cls}">${escapeHtml(action)}</span>`;
  }

  function syncWorkspaceView() {
    const isLogs = state.activeWorkspace === 'logs' &&
      state.dashboard &&
      state.dashboard.currentUser &&
      state.dashboard.currentUser.role === 'Head';

    if (isLogs) {
      el.dashboardWorkspace.classList.add('hidden');
      el.activityLogsPanel.classList.remove('hidden');
      el.navOverviewLink.className = 'flex items-center gap-2.5 px-3 py-2 rounded-lg text-sm font-medium text-neutral-600 hover:bg-alabaster hover:text-charcoal transition';
      el.navActivityLogsBtn.className = 'w-full flex items-center gap-2.5 px-3 py-2 rounded-lg text-sm font-medium bg-mintTint/70 text-tealPrimary transition text-left';
      renderActivityLogsPanel();
    } else {
      el.activityLogsPanel.classList.add('hidden');
      el.dashboardWorkspace.classList.remove('hidden');
      el.navOverviewLink.className = 'flex items-center gap-2.5 px-3 py-2 rounded-lg text-sm font-medium bg-mintTint/70 text-tealPrimary';
      if (state.dashboard && state.dashboard.currentUser && state.dashboard.currentUser.role === 'Head') {
        el.navActivityLogsBtn.className = 'w-full flex items-center gap-2.5 px-3 py-2 rounded-lg text-sm font-medium text-neutral-600 hover:bg-alabaster hover:text-charcoal transition text-left';
      }
    }
  }

  async function loadActivityLogs() {
    if (!state.session || !state.session.user || state.session.user.role !== 'Head') return;
    state.logsLoading = true;
    renderActivityLogsPanel();
    try {
      const res = await apiRequest('/api/logs?role=Head');
      state.activityLogs = Array.isArray(res.logs) ? res.logs : [];
    } finally {
      state.logsLoading = false;
      renderActivityLogsPanel();
    }
  }

  function renderActivityLogsPanel() {
    if (!el.activityLogsPanel) return;
    const logs = state.activityLogs || [];
    const q = (state.logsSearchQuery || '').trim().toLowerCase();
    const filtered = q
      ? logs.filter((item) =>
          (item.timestamp || '').toLowerCase().includes(q) ||
          (item.userId || '').toLowerCase().includes(q) ||
          (item.name || '').toLowerCase().includes(q) ||
          (item.role || '').toLowerCase().includes(q) ||
          (item.action || '').toLowerCase().includes(q) ||
          (item.details || '').toLowerCase().includes(q))
      : logs;

    const rowsHtml = filtered.map((log) => `
      <tr class="border-b border-borderSubtle/70 hover:bg-alabaster/70 transition">
        <td class="py-3 px-4 font-mono-num text-xs text-neutral-600 whitespace-nowrap">${escapeHtml(log.timestamp || '')}</td>
        <td class="py-3 px-4">
          <div class="text-sm font-semibold text-charcoal">${escapeHtml(log.name || 'Unknown')}</div>
          ${log.userId ? `<div class="text-[11px] font-mono-num text-neutral-400">${escapeHtml(log.userId)}</div>` : ''}
        </td>
        <td class="py-3 px-4 whitespace-nowrap">${getRoleBadge(log.role || 'Employee')}</td>
        <td class="py-3 px-4 whitespace-nowrap">${getActionBadge(log.action || '')}</td>
        <td class="py-3 px-4 text-xs text-neutral-600 leading-relaxed">${escapeHtml(log.details || '')}</td>
      </tr>
    `).join('');

    el.activityLogsPanel.innerHTML = `
      <div class="flex flex-col sm:flex-row sm:items-center justify-between gap-3 pb-4 border-b border-borderSubtle">
        <div>
          <div class="flex items-center gap-2.5">
            <h2 class="font-heading text-lg font-bold text-charcoal">System Activity Logs</h2>
            <span class="px-2.5 py-0.5 rounded-full text-[11px] font-mono-num font-semibold bg-mintTint text-tealPrimary border border-borderSubtle">${filtered.length} ${filtered.length === 1 ? 'entry' : 'entries'}</span>
          </div>
          <p class="text-xs text-neutral-500 mt-0.5">Head-only audit trail persisted via C++ file handling (<span class="font-mono-num">logs.csv</span>) · Newest first</p>
        </div>

        <div class="flex items-center gap-2.5">
          <div class="relative w-full sm:w-72">
            <svg class="w-4 h-4 text-neutral-400 absolute left-3 top-1/2 -translate-y-1/2 pointer-events-none" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24">
              <path stroke-linecap="round" stroke-linejoin="round" d="M21 21l-6-6m2-5a7 7 0 11-14 0 7 7 0 0114 0z"/>
            </svg>
            <input id="logs-search-input" type="text" value="${escapeHtml(state.logsSearchQuery)}"
              placeholder="Search user, role, action, details..."
              class="w-full pl-9 pr-3 py-2 rounded-lg border border-borderSubtle bg-alabaster/70 text-xs text-charcoal placeholder:text-neutral-400 focus:outline-none focus:ring-2 focus:ring-tealPrimary/25 focus:border-tealPrimary transition" />
          </div>
          <button type="button" id="logs-back-btn"
            class="px-3 py-2 rounded-lg border border-borderSubtle bg-white hover:bg-mintTint/30 text-xs font-semibold text-charcoal transition whitespace-nowrap">
            Back to Overview
          </button>
        </div>
      </div>

      ${state.logsLoading ? `
        <div class="py-12 text-center text-sm text-neutral-500">Loading activity logs from C++ backend...</div>
      ` : filtered.length === 0 ? `
        <div class="py-12 text-center">
          <div class="text-sm font-semibold text-charcoal">No activity logs found</div>
          <p class="text-xs text-neutral-500 mt-1">${q ? 'Try clearing or adjusting your search query.' : 'Logins, logouts, user changes, and task events will appear here.'}</p>
        </div>
      ` : `
        <div class="mt-4 overflow-x-auto rounded-xl border border-borderSubtle">
          <table class="w-full text-left border-collapse">
            <thead>
              <tr class="bg-alabaster border-b border-borderSubtle text-[11px] font-semibold uppercase tracking-wider text-neutral-500">
                <th class="py-3 px-4">Timestamp</th>
                <th class="py-3 px-4">User Name</th>
                <th class="py-3 px-4">Role</th>
                <th class="py-3 px-4">Action</th>
                <th class="py-3 px-4">Details</th>
              </tr>
            </thead>
            <tbody class="bg-white divide-y divide-borderSubtle/50">
              ${rowsHtml}
            </tbody>
          </table>
        </div>
      `}
    `;

    const searchInput = document.getElementById('logs-search-input');
    if (searchInput) {
      searchInput.addEventListener('input', (e) => {
        const pos = e.target.selectionStart;
        state.logsSearchQuery = e.target.value;
        renderActivityLogsPanel();
        const nextInput = document.getElementById('logs-search-input');
        if (nextInput) {
          nextInput.focus();
          if (typeof pos === 'number') nextInput.setSelectionRange(pos, pos);
        }
      });
    }

    const backBtn = document.getElementById('logs-back-btn');
    if (backBtn) {
      backBtn.addEventListener('click', () => {
        state.activeWorkspace = 'dashboard';
        syncWorkspaceView();
      });
    }
  }

  // ==========================================================================
  // KPI Strip Renderer
  // ==========================================================================

  function renderKPIs(d) {
    const role = d.currentUser.role;
    const dir = d.directory || [];
    const tasks = d.tasks || [];
    const stats = d.stats || {};

    if (role === 'Head') {
      const totalPayroll = dir.reduce((sum, u) => sum + (u.salaryVisible ? Number(u.salary || 0) : 0), 0);
      const verified = stats.verifiedTasks || 0;
      el.kpiStrip.innerHTML = `
        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Total Org Payroll</span>
            <span class="p-1.5 rounded-lg bg-mintTint text-tealPrimary">
              <svg class="w-4 h-4" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M12 8c-1.657 0-3 .895-3 2s1.343 2 3 2 3 .895 3 2-1.343 2-3 2m0-8c1.11 0 2.08.402 2.599 1M12 8V7m0 1v8m0 0v1m0-1c-1.11 0-2.08-.402-2.599-1M21 12a9 9 0 11-18 0 9 9 0 0118 0z"/></svg>
            </span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${formatCurrency(totalPayroll)}</div>
          <p class="mt-1 text-xs text-neutral-500">Annualized across ${dir.length} Managers &amp; Employees</p>
        </div>

        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Total Workforce</span>
            <span class="p-1.5 rounded-lg bg-mintTint text-tealPrimary">
              <svg class="w-4 h-4" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M17 20h5v-2a3 3 0 00-5.356-1.857M17 20H7m10 0v-2c0-.656-.126-1.283-.356-1.857M7 20H2v-2a3 3 0 015.356-1.857M7 20v-2c0-.656.126-1.283.356-1.857m0 0a5.002 5.002 0 019.288 0M15 7a3 3 0 11-6 0 3 3 0 016 0z"/></svg>
            </span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${stats.visibleUsers || dir.length}</div>
          <p class="mt-1 text-xs text-neutral-500"><span class="font-semibold text-tealPrimary">${stats.managersCount || 0}</span> Managers &middot; <span class="font-semibold text-charcoal">${stats.employeesCount || 0}</span> Employees</p>
        </div>

        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Active Tasks Overview</span>
            <span class="px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-[#DCFCE7] text-[#14532D] border border-emerald-200">${verified} Verified Done</span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${tasks.length}</div>
          <p class="mt-1 text-xs text-neutral-500">${stats.submittedTasks || 0} awaiting verification &middot; ${stats.inProgressTasks || 0} in progress</p>
        </div>
      `;
    } else if (role === 'Manager') {
      const empPayroll = dir
        .filter((u) => u.role === 'Employee' && u.salaryVisible)
        .reduce((sum, u) => sum + Number(u.salary || 0), 0);
      const headDirectives = tasks.filter((t) => t.assignedTo === d.currentUser.id).length;
      const awaitingReview = tasks.filter((t) => t.assignedBy === d.currentUser.id && t.status === 'Submitted by Employee').length;

      el.kpiStrip.innerHTML = `
        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Employee Payroll Total</span>
            <span class="px-2 py-0.5 rounded-full text-[10px] font-semibold bg-slate-100 text-slate-600">Mgrs Masked</span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${formatCurrency(empPayroll)}</div>
          <p class="mt-1 text-xs text-neutral-500">Covers ${stats.employeesCount || 0} Employees (Manager salaries restricted)</p>
        </div>

        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Directory Scope</span>
            <span class="p-1.5 rounded-lg bg-mintTint text-tealPrimary">
              <svg class="w-4 h-4" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M12 4.354a4 4 0 110 5.292M15 21H3v-1a6 6 0 0112 0v1zm0 0h6v-1a6 6 0 00-9-5.197M13 7a4 4 0 11-8 0 4 4 0 018 0z"/></svg>
            </span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${dir.length}</div>
          <p class="mt-1 text-xs text-neutral-500">${stats.managersCount || 0} Peer Managers &middot; ${stats.employeesCount || 0} Employees</p>
        </div>

        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Incoming Head Directives</span>
            ${awaitingReview > 0
              ? `<span class="px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-[#FEF3C7] text-[#78350F] border border-amber-200">${awaitingReview} To Verify</span>`
              : `<span class="px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-[#DCFCE7] text-[#14532D]">Queue Clear</span>`}
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${headDirectives}</div>
          <p class="mt-1 text-xs text-neutral-500">${tasks.filter((t) => t.assignedBy === d.currentUser.id).length} tasks delegated to Employees</p>
        </div>
      `;
    } else {
      // Employee KPIs
      const completedCount = tasks.filter((t) => t.status === 'Submitted by Employee' || t.status === 'Verified Done').length;
      const verifiedCount = tasks.filter((t) => t.status === 'Verified Done').length;
      const activeCount = tasks.length - completedCount;

      el.kpiStrip.innerHTML = `
        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">My Assigned Tasks</span>
            <span class="p-1.5 rounded-lg bg-mintTint text-tealPrimary">
              <svg class="w-4 h-4" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M9 5H7a2 2 0 00-2 2v12a2 2 0 002 2h10a2 2 0 002-2V7a2 2 0 00-2-2h-2M9 5a2 2 0 002 2h2a2 2 0 002-2M9 5a2 2 0 012-2h2a2 2 0 012 2"/></svg>
            </span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${tasks.length}</div>
          <p class="mt-1 text-xs text-neutral-500">${activeCount} active assignment${activeCount === 1 ? '' : 's'} remaining</p>
        </div>

        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Peer Employee Directory</span>
            <span class="px-2 py-0.5 rounded-full text-[10px] font-semibold bg-slate-100 text-slate-600">Peer Scope</span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${dir.length}</div>
          <p class="mt-1 text-xs text-neutral-500">Colleagues across engineering, product &amp; ops</p>
        </div>

        <div class="ems-card ems-kpi-card p-5">
          <div class="flex items-center justify-between">
            <span class="text-xs font-semibold uppercase tracking-wider text-neutral-500">Completed Tasks</span>
            <span class="px-2.5 py-0.5 rounded-full text-[11px] font-semibold bg-[#DCFCE7] text-[#14532D] border border-emerald-200">${verifiedCount} Verified</span>
          </div>
          <div class="mt-3 font-heading text-2xl sm:text-3xl font-bold font-mono-num text-charcoal">${completedCount}</div>
          <p class="mt-1 text-xs text-neutral-500">Submitted for review or verified done</p>
        </div>
      `;
    }
  }

  // ==========================================================================
  // Directory Panel (Left Panel)
  // ==========================================================================

  function renderDirectoryPanel(d) {
    const role = d.currentUser.role;
    const allUsers = d.directory || [];
    const q = state.dirSearchQuery.trim().toLowerCase();

    const filtered = allUsers.filter((u) => {
      if (role !== 'Employee' && state.dirFilterRole !== 'All') {
        if (state.dirFilterRole === 'Managers' && u.role !== 'Manager') return false;
        if (state.dirFilterRole === 'Employees' && u.role !== 'Employee') return false;
      }
      if (q) {
        const hay = `${u.name} ${u.designation} ${u.department} ${u.role} ${u.id} ${u.reportingManager || ''}`.toLowerCase();
        if (!hay.includes(q)) return false;
      }
      return true;
    });

    const isEmployee = role === 'Employee';
    const isManager = role === 'Manager';
    const isHead = role === 'Head';

    const title = isHead
      ? 'Workforce & Salary Roster'
      : isManager
        ? 'Organization Directory'
        : 'Colleague Directory';

    const subtitle = isHead
      ? 'Full salary transparency across Managers & Employees'
      : isManager
        ? 'Employee salaries visible; peer Manager salaries restricted by backend'
        : 'Peer Employees only — salaries & executive directory hidden';

    const filterPillsHtml = isEmployee ? '' : `
      <div class="inline-flex p-1 rounded-lg bg-alabaster border border-borderSubtle">
        ${['All', 'Managers', 'Employees'].map((pill) => {
          const active = state.dirFilterRole === pill;
          return `<button type="button" data-dir-filter="${pill}"
            class="dir-filter-btn px-3 py-1 rounded-md text-xs font-semibold transition ${
              active ? 'bg-tealPrimary text-white shadow-sm' : 'text-neutral-600 hover:text-charcoal'
            }">${pill}</button>`;
        }).join('')}
      </div>
    `;

    const addBtnHtml = isEmployee ? '' : `
      <button type="button" id="panel-add-user-btn"
        class="px-3 py-1.5 rounded-lg bg-tealPrimary hover:bg-tealHover text-white text-xs font-semibold shadow-sm transition flex items-center gap-1.5">
        <svg class="w-3.5 h-3.5" fill="none" stroke="currentColor" stroke-width="2.5" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M12 4v16m8-8H4"/></svg>
        <span>${isHead ? '+ Add Member' : '+ Add Employee'}</span>
      </button>
    `;

    let tableHeader = '';
    let rowsHtml = '';

    if (isEmployee) {
      tableHeader = `
        <tr class="text-left text-[11px] font-semibold uppercase tracking-wider text-neutral-500 border-b border-borderSubtle">
          <th class="pb-2.5 pr-3">Employee</th>
          <th class="pb-2.5 pr-3">Department</th>
          <th class="pb-2.5 pr-3">Reporting Manager</th>
          <th class="pb-2.5 text-right">Status</th>
        </tr>
      `;
      rowsHtml = filtered.map((u) => `
        <tr class="border-b border-borderSubtle/50 last:border-0 hover:bg-alabaster/70 transition">
          <td class="py-3 pr-3">
            <div class="font-semibold text-sm text-charcoal">${escapeHtml(u.name)}</div>
            <div class="text-xs text-neutral-500">${escapeHtml(u.designation)}</div>
          </td>
          <td class="py-3 pr-3 text-xs font-medium text-neutral-700">${escapeHtml(u.department)}</td>
          <td class="py-3 pr-3 text-xs text-neutral-600">${escapeHtml(u.reportingManager || 'Department Lead')}</td>
          <td class="py-3 text-right">
            <span class="inline-flex items-center gap-1 px-2 py-0.5 rounded-full text-[11px] font-semibold bg-[#DCFCE7] text-[#14532D]">
              <span class="w-1.5 h-1.5 rounded-full bg-emerald-600"></span>
              Active
            </span>
          </td>
        </tr>
      `).join('');
    } else {
      tableHeader = `
        <tr class="text-left text-[11px] font-semibold uppercase tracking-wider text-neutral-500 border-b border-borderSubtle">
          <th class="pb-2.5 pr-3">Member</th>
          <th class="pb-2.5 pr-3">Role &amp; Dept</th>
          <th class="pb-2.5 pr-3 text-right">Annual Salary</th>
          <th class="pb-2.5 text-right">Action</th>
        </tr>
      `;
      rowsHtml = filtered.map((u) => {
        const salaryCell = u.salaryVisible
          ? `<span class="font-mono-num text-sm font-semibold text-charcoal">${formatCurrency(u.salary)}</span>`
          : `<span class="inline-flex items-center gap-1 px-2 py-0.5 rounded-md bg-slate-100 border border-slate-200 text-slate-600 text-[11px] font-medium">
              <svg class="w-3 h-3 text-slate-500" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M12 15v2m-6 4h12a2 2 0 002-2v-6a2 2 0 00-2-2H6a2 2 0 00-2 2v6a2 2 0 002 2zm10-10V7a4 4 0 00-8 0v4h8z"/></svg>
              Restricted
            </span>`;

        const canDelete = isHead || (isManager && u.role === 'Employee');
        const deleteCell = canDelete
          ? `<button type="button" data-delete-id="${escapeHtml(u.id)}" data-delete-name="${escapeHtml(u.name)}" data-delete-role="${escapeHtml(u.role)}"
              title="Remove ${escapeHtml(u.name)}"
              class="delete-user-btn p-1.5 rounded-lg text-neutral-400 hover:text-red-600 hover:bg-red-50 transition">
              <svg class="w-4 h-4" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M19 7l-.867 12.142A2 2 0 0116.138 21H7.862a2 2 0 01-1.995-1.858L5 7m5 4v6m4-6v6m1-10V4a1 1 0 00-1-1h-4a1 1 0 00-1 1v3M4 7h16"/></svg>
            </button>`
          : `<span class="text-[11px] text-neutral-400 italic">Protected</span>`;

        return `
          <tr class="border-b border-borderSubtle/50 last:border-0 hover:bg-alabaster/70 transition">
            <td class="py-3 pr-3">
              <div class="flex items-center gap-2.5">
                <div class="w-8 h-8 rounded-full bg-mintTint text-tealPrimary flex items-center justify-center font-heading font-bold text-xs shrink-0">
                  ${escapeHtml(getInitials(u.name))}
                </div>
                <div>
                  <div class="font-semibold text-sm text-charcoal leading-tight">${escapeHtml(u.name)}</div>
                  <div class="text-xs text-neutral-500">${escapeHtml(u.designation)} &middot; <span class="font-mono-num">${escapeHtml(u.id)}</span></div>
                </div>
              </div>
            </td>
            <td class="py-3 pr-3">
              <div>${getRoleBadge(u.role)}</div>
              <div class="text-xs text-neutral-500 mt-1">${escapeHtml(u.department)}</div>
            </td>
            <td class="py-3 pr-3 text-right">${salaryCell}</td>
            <td class="py-3 text-right">${deleteCell}</td>
          </tr>
        `;
      }).join('');
    }

    el.directoryPanel.innerHTML = `
      <div class="flex flex-wrap items-start justify-between gap-3 mb-4">
        <div>
          <h2 class="font-heading text-lg font-bold text-charcoal">${title}</h2>
          <p class="text-xs text-neutral-500 mt-0.5">${subtitle}</p>
        </div>
        ${addBtnHtml}
      </div>

      <div class="flex flex-wrap items-center justify-between gap-2.5 mb-4">
        ${filterPillsHtml}
        <div class="relative flex-1 min-w-[180px]">
          <svg class="w-4 h-4 text-neutral-400 absolute left-3 top-1/2 -translate-y-1/2" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M21 21l-6-6m2-5a7 7 0 11-14 0 7 7 0 0114 0z"/></svg>
          <input id="dir-search-input" type="text" value="${escapeHtml(state.dirSearchQuery)}"
            placeholder="Search name, dept, role..."
            class="w-full pl-9 pr-3 py-1.5 rounded-lg border border-borderSubtle bg-alabaster/60 focus:bg-white focus:outline-none focus:ring-2 focus:ring-tealPrimary/30 focus:border-tealPrimary text-xs" />
        </div>
      </div>

      <div class="overflow-x-auto">
        <table class="w-full">
          <thead>${tableHeader}</thead>
          <tbody>
            ${rowsHtml || `<tr><td colspan="4" class="py-8 text-center text-xs text-neutral-500">No matching members found.</td></tr>`}
          </tbody>
        </table>
      </div>
    `;

    // Bind Directory Events
    const searchInput = document.getElementById('dir-search-input');
    if (searchInput) {
      searchInput.addEventListener('input', (e) => {
        state.dirSearchQuery = e.target.value;
        const caret = e.target.selectionStart;
        renderDirectoryPanel(state.dashboard);
        const restored = document.getElementById('dir-search-input');
        if (restored) {
          restored.focus();
          restored.setSelectionRange(caret, caret);
        }
      });
    }

    el.directoryPanel.querySelectorAll('.dir-filter-btn').forEach((btn) => {
      btn.addEventListener('click', () => {
        state.dirFilterRole = btn.dataset.dirFilter;
        renderDirectoryPanel(state.dashboard);
      });
    });

    const panelAddBtn = document.getElementById('panel-add-user-btn');
    if (panelAddBtn) {
      panelAddBtn.addEventListener('click', openAddUserModal);
    }

    el.directoryPanel.querySelectorAll('.delete-user-btn').forEach((btn) => {
      btn.addEventListener('click', () => {
        openConfirmDeleteModal({
          id: btn.dataset.deleteId,
          name: btn.dataset.deleteName,
          role: btn.dataset.deleteRole
        });
      });
    });
  }

  // ==========================================================================
  // Tasks Panel (Right Panel — Role-Specific)
  // ==========================================================================

  function renderTasksPanel(d) {
    const role = d.currentUser.role;
    if (role === 'Head') {
      renderHeadTasksPanel(d);
    } else if (role === 'Manager') {
      renderManagerTasksPanel(d);
    } else {
      renderEmployeeTasksPanel(d);
    }
  }

  function renderEmployeeMultiSelect(scopeKey, employees) {
    if (!employees || employees.length === 0) {
      return '<p class="text-xs text-neutral-500 py-2">No employees available to assign.</p>';
    }
    const itemsHtml = employees.map((emp) => `
      <label class="emp-ms-pill flex items-start gap-2 p-2 rounded-lg border border-borderSubtle bg-white hover:border-tealPrimary/60 cursor-pointer transition select-none">
        <input type="checkbox" value="${escapeHtml(emp.id)}" data-ms-check="${escapeHtml(scopeKey)}"
          class="mt-0.5 rounded border-borderSubtle text-tealPrimary focus:ring-tealPrimary/30 accent-[#005C55]" />
        <div class="min-w-0">
          <div class="text-xs font-semibold text-charcoal truncate">${escapeHtml(emp.name)}</div>
          <div class="text-[10px] text-neutral-500 truncate">${escapeHtml(emp.designation)} &middot; ${escapeHtml(emp.department)}</div>
        </div>
      </label>
    `).join('');

    return `
      <div class="rounded-xl border border-borderSubtle bg-white p-3" data-ms-scope="${escapeHtml(scopeKey)}">
        <div class="flex flex-wrap items-center justify-between gap-2 mb-2">
          <span class="text-[11px] font-semibold uppercase tracking-wider text-neutral-600">Select Employee(s)</span>
          <div class="flex items-center gap-2">
            <span data-ms-badge="${escapeHtml(scopeKey)}"
              class="font-mono-num text-[10px] font-semibold px-2 py-0.5 rounded-full bg-mintTint/70 text-tealPrimary">0 selected</span>
            <button type="button" data-ms-toggle-all="${escapeHtml(scopeKey)}"
              class="text-[11px] font-semibold text-tealPrimary hover:text-tealHover underline-offset-2 hover:underline">
              Select All
            </button>
          </div>
        </div>
        <div class="max-h-44 overflow-y-auto grid grid-cols-1 sm:grid-cols-2 gap-1.5 pr-0.5">
          ${itemsHtml}
        </div>
      </div>
    `;
  }

  function bindEmployeeMultiSelect(container, scopeKey) {
    const root = container.querySelector(`[data-ms-scope="${scopeKey}"]`);
    if (!root) return;
    const badge = root.querySelector(`[data-ms-badge="${scopeKey}"]`);
    const toggleBtn = root.querySelector(`[data-ms-toggle-all="${scopeKey}"]`);
    const checkboxes = Array.from(root.querySelectorAll(`[data-ms-check="${scopeKey}"]`));

    function syncUI() {
      const checkedCount = checkboxes.filter((cb) => cb.checked).length;
      if (badge) {
        badge.textContent = checkedCount === 1
          ? '1 Employee selected'
          : `${checkedCount} Employees selected`;
      }
      if (toggleBtn) {
        toggleBtn.textContent = (checkedCount === checkboxes.length && checkboxes.length > 0)
          ? 'Clear'
          : 'Select All';
      }
      checkboxes.forEach((cb) => {
        const pill = cb.closest('.emp-ms-pill');
        if (!pill) return;
        if (cb.checked) {
          pill.classList.add('border-tealPrimary', 'bg-mintTint/40');
        } else {
          pill.classList.remove('border-tealPrimary', 'bg-mintTint/40');
        }
      });
    }

    checkboxes.forEach((cb) => cb.addEventListener('change', syncUI));

    if (toggleBtn) {
      toggleBtn.addEventListener('click', () => {
        const allChecked = checkboxes.every((cb) => cb.checked);
        checkboxes.forEach((cb) => {
          cb.checked = !allChecked;
        });
        syncUI();
      });
    }
    syncUI();
  }

  function getSelectedEmployeeIds(container, scopeKey) {
    const checkboxes = container.querySelectorAll(`[data-ms-check="${scopeKey}"]:checked`);
    return Array.from(checkboxes).map((cb) => cb.value);
  }

  // ---- A. Head Tasks Panel ----
  function renderHeadTasksPanel(d) {
    const managers = (d.directory || []).filter((u) => u.role === 'Manager');
    const tasks = d.tasks || [];
    const notifications = d.notifications || [];

    // Group Head->Manager directives with linked Employee subtasks, and batch-group standalone Manager->Employee tasks
    const childByParent = {};
    tasks.forEach((t) => {
      if (t.parentTaskId) {
        if (!childByParent[t.parentTaskId]) childByParent[t.parentTaskId] = [];
        childByParent[t.parentTaskId].push(t);
      }
    });

    const rawTopLevel = tasks.filter((t) => !t.parentTaskId);
    const displayEntries = [];
    const seenDirectGroups = new Set();

    rawTopLevel.forEach((t) => {
      const isHeadToMgr = t.assignedBy === d.currentUser.id || t.assignedToRole === 'Manager';
      if (isHeadToMgr) {
        displayEntries.push({ primary: t, members: childByParent[t.taskId] || [], isHeadToMgr: true });
      } else {
        const groupKey = `${t.assignedBy}::${t.title}::${t.deadline}::${(t.assignedToIds || [t.assignedTo]).join(',')}`;
        if (!seenDirectGroups.has(groupKey)) {
          seenDirectGroups.add(groupKey);
          const groupMembers = rawTopLevel.filter((other) => {
            const oKey = `${other.assignedBy}::${other.title}::${other.deadline}::${(other.assignedToIds || [other.assignedTo]).join(',')}`;
            return oKey === groupKey && !(other.assignedBy === d.currentUser.id || other.assignedToRole === 'Manager');
          });
          displayEntries.push({ primary: t, members: groupMembers, isHeadToMgr: false });
        }
      }
    });

    const notificationsHtml = notifications.length > 0 ? `
      <div class="ems-card p-4 bg-[#DCFCE7]/50 border-emerald-300">
        <div class="flex items-center gap-2 mb-2">
          <span class="w-2 h-2 rounded-full bg-emerald-600 animate-pulse"></span>
          <h3 class="font-heading text-sm font-bold text-[#14532D]">Verified Completion Alerts</h3>
        </div>
        <div class="space-y-1.5">
          ${notifications.map((n) => `
            <div class="text-xs text-[#14532D] bg-white/80 border border-emerald-200 rounded-lg px-3 py-2 flex items-center justify-between gap-2">
              <span>${escapeHtml(n.message)}</span>
              <span class="font-mono-num text-[10px] font-bold px-2 py-0.5 rounded bg-emerald-100 text-emerald-900 shrink-0">${escapeHtml(n.taskId)}</span>
            </div>
          `).join('')}
        </div>
      </div>
    ` : '';

    const managerOptions = managers.map((m) =>
      `<option value="${escapeHtml(m.id)}">${escapeHtml(m.name)} (${escapeHtml(m.department)})</option>`
    ).join('');

    const trackerCardsHtml = displayEntries.map((entry) => {
      const t = entry.primary;
      const members = entry.members;
      const memberNames = members.length > 0
        ? members.map((m) => m.assignedToName)
        : (t.assignedToNames && t.assignedToNames.length > 0 && !entry.isHeadToMgr ? t.assignedToNames : []);

      // Determine live average progress & effective status
      let progress = t.progressPercent;
      if (members.length > 0) {
        const sum = members.reduce((acc, m) => acc + Number(m.progressPercent || 0), 0);
        progress = Math.round(sum / members.length);
      }

      let effectiveStatus = t.status;
      if (members.length > 0) {
        const allVerified = members.every((m) => m.status === 'Verified Done');
        const anySubmitted = members.some((m) => m.status === 'Submitted by Employee');
        const anyInProgress = members.some((m) => m.status === 'In Progress');
        if (allVerified) effectiveStatus = 'Verified Done';
        else if (anySubmitted) effectiveStatus = 'Submitted by Employee';
        else if (anyInProgress) effectiveStatus = 'In Progress';
        else if (entry.isHeadToMgr) effectiveStatus = 'Delegated';
      }

      const assignedDisplay = memberNames.length > 0 ? memberNames.join(', ') : '';
      const flowLine = entry.isHeadToMgr
        ? `<span>Manager: <strong class="text-charcoal">${escapeHtml(t.assignedToName)}</strong></span>
           <span class="text-neutral-300">&rarr;</span>
           <span>Assigned to: <strong class="${assignedDisplay ? 'text-tealPrimary' : 'text-neutral-400 italic'}">${assignedDisplay ? escapeHtml(assignedDisplay) : 'Awaiting Delegation'}</strong></span>`
        : `<span>Manager: <strong class="text-charcoal">${escapeHtml(t.assignedByName)}</strong></span>
           <span class="text-neutral-300">&rarr;</span>
           <span>Assigned to: <strong class="text-tealPrimary">${escapeHtml(assignedDisplay || t.assignedToName)}</strong></span>`;

      const memberPillsHtml = members.length > 0 ? `
        <div class="mt-2.5 flex flex-wrap gap-1.5">
          ${members.map((m) => `
            <span class="inline-flex items-center gap-1.5 px-2 py-0.5 rounded-md text-[10px] font-medium bg-white border border-borderSubtle text-charcoal">
              <span>${escapeHtml(m.assignedToName)}</span>
              <span class="font-mono-num font-bold text-tealPrimary">${m.progressPercent}%</span>
              <span class="text-neutral-400">&middot; ${escapeHtml(m.status === 'Verified Done' ? 'Verified' : m.status)}</span>
            </span>
          `).join('')}
        </div>
      ` : '';

      const barColor = effectiveStatus === 'Verified Done' ? 'bg-emerald-600' : 'bg-tealPrimary';

      return `
        <div class="p-4 rounded-xl border border-borderSubtle bg-alabaster/40 hover:bg-white transition">
          <div class="flex flex-wrap items-start justify-between gap-2">
            <div>
              <div class="flex items-center gap-2">
                <span class="font-mono-num text-[11px] font-bold text-tealPrimary">${escapeHtml(t.taskId)}</span>
                ${members.length > 1 ? `<span class="px-2 py-0.5 rounded-full text-[10px] font-semibold bg-mintTint text-tealPrimary">${members.length} Assignees</span>` : ''}
                ${getPriorityBadge(t.priority)}
              </div>
              <h4 class="font-heading text-sm font-bold text-charcoal mt-1">${escapeHtml(t.title)}</h4>
            </div>
            ${getStatusBadge(effectiveStatus, 'Head')}
          </div>

          <p class="text-xs text-neutral-600 mt-1.5 leading-relaxed">${escapeHtml(t.description || 'No additional instructions provided.')}</p>

          <div class="mt-3 flex flex-wrap items-center gap-2 text-xs text-neutral-600">
            ${flowLine}
            <span class="ml-auto font-mono-num text-[11px] text-neutral-500">Due: ${escapeHtml(t.deadline)}</span>
          </div>

          <div class="mt-3">
            <div class="flex items-center justify-between text-[11px] mb-1">
              <span class="text-neutral-500 font-medium">${members.length > 1 ? 'Combined Group Progress' : 'Execution Progress'}</span>
              <span class="font-mono-num font-bold text-charcoal">${progress}%</span>
            </div>
            <div class="w-full h-2 rounded-full bg-mintTint/70 overflow-hidden">
              <div class="ems-progress-bar h-full rounded-full ${barColor}" style="width: ${progress}%"></div>
            </div>
          </div>

          ${memberPillsHtml}
        </div>
      `;
    }).join('');

    el.tasksPanel.innerHTML = `
      ${notificationsHtml}

      <!-- Assign Directive Form -->
      <div class="ems-card p-5 sm:p-6">
        <div class="mb-4">
          <h2 class="font-heading text-lg font-bold text-charcoal">Assign Directive to Manager</h2>
          <p class="text-xs text-neutral-500 mt-0.5">Dispatch strategic tasks directly to any department Manager</p>
        </div>

        <form id="head-assign-form" class="space-y-3.5">
          <div class="grid grid-cols-1 sm:grid-cols-2 gap-3">
            <div>
              <label for="head-task-mgr" class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Select Manager</label>
              <select id="head-task-mgr" required
                class="w-full px-3 py-2 rounded-lg border border-borderSubtle bg-alabaster/50 focus:bg-white focus:outline-none focus:ring-2 focus:ring-tealPrimary/30 focus:border-tealPrimary text-xs">
                ${managerOptions || '<option value="">No managers available</option>'}
              </select>
            </div>
            <div>
              <label for="head-task-title" class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Task Title</label>
              <input id="head-task-title" type="text" required placeholder="e.g. Cloud Cost Optimization"
                class="w-full px-3 py-2 rounded-lg border border-borderSubtle bg-alabaster/50 focus:bg-white focus:outline-none focus:ring-2 focus:ring-tealPrimary/30 focus:border-tealPrimary text-xs" />
            </div>
          </div>

          <div class="grid grid-cols-1 sm:grid-cols-2 gap-3">
            <div>
              <label for="head-task-deadline" class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Deadline</label>
              <input id="head-task-deadline" type="date" required value="2026-12-28"
                class="w-full px-3 py-2 rounded-lg border border-borderSubtle bg-alabaster/50 focus:bg-white focus:outline-none focus:ring-2 focus:ring-tealPrimary/30 focus:border-tealPrimary text-xs font-mono-num" />
            </div>
            <div>
              <label for="head-task-priority" class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Priority</label>
              <select id="head-task-priority"
                class="w-full px-3 py-2 rounded-lg border border-borderSubtle bg-alabaster/50 focus:bg-white focus:outline-none focus:ring-2 focus:ring-tealPrimary/30 focus:border-tealPrimary text-xs">
                <option value="Medium">Medium</option>
                <option value="High" selected>High</option>
                <option value="Critical">Critical</option>
                <option value="Low">Low</option>
              </select>
            </div>
          </div>

          <div>
            <label for="head-task-desc" class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Instructions</label>
            <textarea id="head-task-desc" rows="2" required placeholder="Describe deliverables, scope, and acceptance criteria..."
              class="w-full px-3 py-2 rounded-lg border border-borderSubtle bg-alabaster/50 focus:bg-white focus:outline-none focus:ring-2 focus:ring-tealPrimary/30 focus:border-tealPrimary text-xs"></textarea>
          </div>

          <div class="flex justify-end">
            <button type="submit"
              class="px-4 py-2 rounded-lg bg-tealPrimary hover:bg-tealHover text-white text-xs font-semibold shadow-sm transition flex items-center gap-1.5">
              <svg class="w-3.5 h-3.5" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M12 19l9 2-9-18-9 18 9-2zm0 0v-8"/></svg>
              <span>Assign to Manager</span>
            </button>
          </div>
        </form>
      </div>

      <!-- Live Task & Progress Tracker -->
      <div class="ems-card p-5 sm:p-6">
        <div class="flex items-center justify-between mb-4">
          <div>
            <h2 class="font-heading text-lg font-bold text-charcoal">Live Task &amp; Progress Tracker</h2>
            <p class="text-xs text-neutral-500 mt-0.5">Real-time execution status from Manager delegation to Employee sign-off</p>
          </div>
          <span class="font-mono-num text-xs font-semibold px-2.5 py-1 rounded-lg bg-alabaster border border-borderSubtle">${displayEntries.length} Tracked</span>
        </div>
        <div class="space-y-3">
          ${trackerCardsHtml || renderEmptyTaskState('No tasks assigned yet', 'Use the Assign Directive form above to dispatch a task to a Manager.')}
        </div>
      </div>
    `;

    const assignForm = document.getElementById('head-assign-form');
    if (assignForm) {
      assignForm.addEventListener('submit', async (e) => {
        e.preventDefault();
        try {
          await apiRequest('/api/tasks/assign', {
            method: 'POST',
            body: {
              requesterId: d.currentUser.id,
              requesterRole: d.currentUser.role,
              assignedTo: document.getElementById('head-task-mgr').value,
              title: document.getElementById('head-task-title').value,
              deadline: document.getElementById('head-task-deadline').value,
              priority: document.getElementById('head-task-priority').value,
              description: document.getElementById('head-task-desc').value
            }
          });
          showToast('Directive assigned to Manager and saved to tasks.csv.', 'success');
          await loadDashboard();
        } catch (err) {
          showToast(err.message, 'error');
        }
      });
    }
  }

  // ---- B. Manager Tasks Panel ----
  function renderManagerTasksPanel(d) {
    const employees = (d.directory || []).filter((u) => u.role === 'Employee');
    const tasks = d.tasks || [];
    const curId = d.currentUser.id;

    const headDirectives = tasks.filter((t) => t.assignedTo === curId);
    const delegatedTasks = tasks.filter((t) => t.assignedBy === curId);

    const directivesHtml = headDirectives.map((t) => {
      const linkedChildren = delegatedTasks.filter((c) => c.parentTaskId === t.taskId);
      const isPending = t.status === 'Pending';

      let delegationBlock = '';
      if (isPending) {
        const scopeKey = `delegate-${t.taskId}`;
        delegationBlock = `
          <div class="mt-3 pt-3 border-t border-borderSubtle/60 space-y-2.5">
            ${renderEmployeeMultiSelect(scopeKey, employees)}
            <div class="flex justify-end">
              <button type="button" data-delegate-btn="${escapeHtml(t.taskId)}"
                class="delegate-task-btn px-4 py-2 rounded-lg bg-tealPrimary hover:bg-tealHover text-white text-xs font-semibold shadow-sm transition">
                Delegate / Assign
              </button>
            </div>
          </div>
        `;
      } else if (linkedChildren.length > 0) {
        const allAssignedNames = linkedChildren.map((c) => c.assignedToName).join(', ');
        delegationBlock = `
          <div class="mt-3 pt-3 border-t border-borderSubtle/60 space-y-2.5">
            <div class="text-xs text-neutral-600">
              Assigned to: <strong class="text-tealPrimary">${escapeHtml(allAssignedNames)}</strong>
            </div>
            ${linkedChildren.map((child) => `
              <div class="p-3 rounded-lg bg-white border border-borderSubtle/80">
                <div class="flex flex-wrap items-center justify-between gap-2">
                  <div class="text-xs">
                    <span class="font-semibold text-tealPrimary">${escapeHtml(child.assignedToName)}</span>
                    <span class="font-mono-num text-[11px] text-neutral-400 ml-1">(${escapeHtml(child.taskId)})</span>
                  </div>
                  ${getStatusBadge(child.status, 'Manager')}
                </div>
                <div class="mt-2">
                  <div class="flex items-center justify-between text-[11px] mb-1">
                    <span class="text-neutral-500">Employee Progress</span>
                    <span class="font-mono-num font-bold text-charcoal">${child.progressPercent}%</span>
                  </div>
                  <div class="w-full h-2 rounded-full bg-mintTint/70 overflow-hidden">
                    <div class="ems-progress-bar h-full rounded-full ${child.status === 'Verified Done' ? 'bg-emerald-600' : 'bg-tealPrimary'}" style="width: ${child.progressPercent}%"></div>
                  </div>
                </div>
                ${child.status === 'Submitted by Employee' ? `
                  <div class="mt-2.5 flex justify-end">
                    <button type="button" data-approve-task="${escapeHtml(child.taskId)}"
                      class="approve-task-btn px-3.5 py-1.5 rounded-lg bg-emerald-700 hover:bg-emerald-800 text-white text-xs font-semibold shadow-sm transition flex items-center gap-1.5">
                      <svg class="w-3.5 h-3.5" fill="none" stroke="currentColor" stroke-width="2.5" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M5 13l4 4L19 7"/></svg>
                      <span>Verify &amp; Notify Head</span>
                    </button>
                  </div>
                ` : ''}
              </div>
            `).join('')}
          </div>
        `;
      }

      return `
        <div class="p-4 rounded-xl border border-borderSubtle bg-alabaster/50">
          <div class="flex flex-wrap items-start justify-between gap-2">
            <div>
              <div class="flex items-center gap-2">
                <span class="font-mono-num text-[11px] font-bold text-tealPrimary">${escapeHtml(t.taskId)}</span>
                ${getPriorityBadge(t.priority)}
              </div>
              <h4 class="font-heading text-sm font-bold text-charcoal mt-1">${escapeHtml(t.title)}</h4>
            </div>
            ${getStatusBadge(t.status, 'Manager')}
          </div>
          <p class="text-xs text-neutral-600 mt-1.5">${escapeHtml(t.description || 'No instructions.')}</p>
          <div class="mt-2 flex items-center justify-between text-[11px] text-neutral-500">
            <span>From: <strong class="text-charcoal">${escapeHtml(t.assignedByName)}</strong></span>
            <span class="font-mono-num">Deadline: ${escapeHtml(t.deadline)}</span>
          </div>
          ${delegationBlock}
        </div>
      `;
    }).join('');

    const delegatedCardsHtml = delegatedTasks.map((t) => {
      const canVerify = t.status === 'Submitted by Employee';
      const groupNames = (t.assignedToNames && t.assignedToNames.length > 1)
        ? t.assignedToNames.join(', ')
        : '';

      return `
        <div class="p-4 rounded-xl border ${canVerify ? 'border-amber-300 bg-amber-50/40' : 'border-borderSubtle bg-alabaster/40'}">
          <div class="flex flex-wrap items-start justify-between gap-2">
            <div>
              <div class="flex items-center gap-2">
                <span class="font-mono-num text-[11px] font-bold text-tealPrimary">${escapeHtml(t.taskId)}</span>
                ${t.parentTaskId ? `<span class="font-mono-num text-[10px] px-1.5 py-0.5 rounded bg-mintTint text-tealPrimary">Parent: ${escapeHtml(t.parentTaskId)}</span>` : ''}
                ${groupNames ? `<span class="px-2 py-0.5 rounded-full text-[10px] font-semibold bg-mintTint text-tealPrimary">Group (${t.assignedToNames.length})</span>` : ''}
                ${getPriorityBadge(t.priority)}
              </div>
              <h4 class="font-heading text-sm font-bold text-charcoal mt-1">${escapeHtml(t.title)}</h4>
            </div>
            ${getStatusBadge(t.status, 'Manager')}
          </div>

          <div class="mt-2 flex flex-wrap items-center justify-between gap-2 text-xs text-neutral-600">
            <span>Assignee: <strong class="text-charcoal">${escapeHtml(t.assignedToName)}</strong></span>
            <span class="font-mono-num text-[11px] text-neutral-500">Due: ${escapeHtml(t.deadline)}</span>
          </div>
          ${groupNames ? `<div class="mt-1 text-[11px] text-neutral-500">Assigned to team: <span class="font-medium text-tealPrimary">${escapeHtml(groupNames)}</span></div>` : ''}

          <div class="mt-2.5">
            <div class="flex items-center justify-between text-[11px] mb-1">
              <span class="text-neutral-500">Progress</span>
              <span class="font-mono-num font-bold text-charcoal">${t.progressPercent}%</span>
            </div>
            <div class="w-full h-2 rounded-full bg-mintTint/70 overflow-hidden">
              <div class="ems-progress-bar h-full rounded-full ${t.status === 'Verified Done' ? 'bg-emerald-600' : 'bg-tealPrimary'}" style="width: ${t.progressPercent}%"></div>
            </div>
          </div>

          ${canVerify ? `
            <div class="mt-3 pt-2.5 border-t border-amber-200 flex items-center justify-between gap-2">
              <span class="text-[11px] font-medium text-[#78350F]">Employee marked work complete. Ready for sign-off.</span>
              <button type="button" data-approve-task="${escapeHtml(t.taskId)}"
                class="approve-task-btn px-3.5 py-1.5 rounded-lg bg-emerald-700 hover:bg-emerald-800 text-white text-xs font-semibold shadow-sm transition flex items-center gap-1.5 shrink-0">
                <svg class="w-3.5 h-3.5" fill="none" stroke="currentColor" stroke-width="2.5" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M5 13l4 4L19 7"/></svg>
                <span>Verify &amp; Notify Head</span>
              </button>
            </div>
          ` : ''}
        </div>
      `;
    }).join('');

    el.tasksPanel.innerHTML = `
      <!-- Work From Head & Delegation Queue -->
      <div class="ems-card p-5 sm:p-6">
        <div class="flex items-center justify-between mb-4">
          <div>
            <h2 class="font-heading text-lg font-bold text-charcoal">Work From Head &amp; Delegation Queue</h2>
            <p class="text-xs text-neutral-500 mt-0.5">Assign Head directives to one or multiple Employees and monitor live progress</p>
          </div>
          <span class="font-mono-num text-xs font-semibold px-2.5 py-1 rounded-lg bg-alabaster border border-borderSubtle">${headDirectives.length} Directives</span>
        </div>
        <div class="space-y-3">
          ${directivesHtml || renderEmptyTaskState('No tasks assigned yet', 'Directives assigned to you by the Head will appear here.')}
        </div>
      </div>

      <!-- Delegated Employee Tasks & Verification -->
      <div class="ems-card p-5 sm:p-6">
        <div class="flex flex-wrap items-center justify-between gap-2 mb-4">
          <div>
            <h2 class="font-heading text-lg font-bold text-charcoal">Employee Tasks &amp; Verification</h2>
            <p class="text-xs text-neutral-500 mt-0.5">Delegate to single or group Employees, review submissions, and notify Head</p>
          </div>
          <button type="button" id="toggle-mgr-direct-form-btn"
            class="px-3 py-1.5 rounded-lg border border-borderSubtle bg-alabaster hover:bg-mintTint/50 text-xs font-semibold text-tealPrimary transition">
            ${state.showManagerDirectTaskForm ? 'Close Form' : '+ Delegate New Task'}
          </button>
        </div>

        ${state.showManagerDirectTaskForm ? `
          <form id="mgr-direct-assign-form" class="mb-4 p-4 rounded-xl bg-alabaster border border-borderSubtle space-y-3">
            ${renderEmployeeMultiSelect('mgr-direct', employees)}
            <div class="grid grid-cols-1 sm:grid-cols-3 gap-3">
              <div class="sm:col-span-1">
                <label class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Task Title</label>
                <input id="mgr-task-title" type="text" required placeholder="e.g. API Load Testing"
                  class="w-full px-3 py-1.5 rounded-lg border border-borderSubtle bg-white text-xs" />
              </div>
              <div>
                <label class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Deadline</label>
                <input id="mgr-task-deadline" type="date" value="2026-12-26" required class="w-full px-3 py-1.5 rounded-lg border border-borderSubtle bg-white text-xs font-mono-num" />
              </div>
              <div>
                <label class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Priority</label>
                <select id="mgr-task-priority" class="w-full px-3 py-1.5 rounded-lg border border-borderSubtle bg-white text-xs">
                  <option value="Medium" selected>Medium</option>
                  <option value="High">High</option>
                  <option value="Critical">Critical</option>
                  <option value="Low">Low</option>
                </select>
              </div>
            </div>
            <div>
              <label class="block text-[11px] font-semibold uppercase tracking-wider text-neutral-600 mb-1">Instructions</label>
              <textarea id="mgr-task-desc" rows="2" required placeholder="Describe task expectations..."
                class="w-full px-3 py-1.5 rounded-lg border border-borderSubtle bg-white text-xs"></textarea>
            </div>
            <div class="flex justify-end">
              <button type="submit" class="px-4 py-2 rounded-lg bg-tealPrimary hover:bg-tealHover text-white text-xs font-semibold shadow-sm transition">
                Delegate / Assign
              </button>
            </div>
          </form>
        ` : ''}

        <div class="space-y-3">
          ${delegatedCardsHtml || renderEmptyTaskState('No delegated tasks yet', 'Assign a Head directive or delegate a new task to an Employee.')}
        </div>
      </div>
    `;

    // Initialize multi-select checklist handlers
    headDirectives.forEach((t) => {
      if (t.status === 'Pending') {
        bindEmployeeMultiSelect(el.tasksPanel, `delegate-${t.taskId}`);
      }
    });
    if (state.showManagerDirectTaskForm) {
      bindEmployeeMultiSelect(el.tasksPanel, 'mgr-direct');
    }

    // Bind Delegate buttons for Head directives
    el.tasksPanel.querySelectorAll('.delegate-task-btn').forEach((btn) => {
      btn.addEventListener('click', async () => {
        const parentId = btn.dataset.delegateBtn;
        const parentTask = headDirectives.find((t) => t.taskId === parentId);
        const selectedIds = getSelectedEmployeeIds(el.tasksPanel, `delegate-${parentId}`);
        if (!parentTask || selectedIds.length === 0) {
          showToast('Please select at least one Employee to delegate this task.', 'error');
          return;
        }
        try {
          const res = await apiRequest('/api/tasks/assign', {
            method: 'POST',
            body: {
              requesterId: curId,
              requesterRole: 'Manager',
              parentTaskId: parentTask.taskId,
              title: parentTask.title,
              description: parentTask.description,
              deadline: parentTask.deadline,
              priority: parentTask.priority,
              assignedToIds: selectedIds
            }
          });
          showToast(res.message || `Task ${parentTask.taskId} delegated to ${selectedIds.length} Employee(s).`, 'success');
          await loadDashboard();
        } catch (err) {
          showToast(err.message, 'error');
        }
      });
    });

    // Bind Verify & Notify Head buttons
    el.tasksPanel.querySelectorAll('.approve-task-btn').forEach((btn) => {
      btn.addEventListener('click', async () => {
        const taskId = btn.dataset.approveTask;
        try {
          const res = await apiRequest('/api/tasks/update', {
            method: 'POST',
            body: {
              requesterId: curId,
              requesterRole: 'Manager',
              taskId,
              action: 'approve'
            }
          });
          showToast(res.message || `Task ${taskId} verified! Head has been notified.`, 'success');
          await loadDashboard();
        } catch (err) {
          showToast(err.message, 'error');
        }
      });
    });

    const toggleFormBtn = document.getElementById('toggle-mgr-direct-form-btn');
    if (toggleFormBtn) {
      toggleFormBtn.addEventListener('click', () => {
        state.showManagerDirectTaskForm = !state.showManagerDirectTaskForm;
        renderManagerTasksPanel(state.dashboard);
      });
    }

    const mgrDirectForm = document.getElementById('mgr-direct-assign-form');
    if (mgrDirectForm) {
      mgrDirectForm.addEventListener('submit', async (e) => {
        e.preventDefault();
        const selectedIds = getSelectedEmployeeIds(el.tasksPanel, 'mgr-direct');
        if (selectedIds.length === 0) {
          showToast('Please select at least one Employee.', 'error');
          return;
        }
        try {
          const res = await apiRequest('/api/tasks/assign', {
            method: 'POST',
            body: {
              requesterId: curId,
              requesterRole: 'Manager',
              assignedToIds: selectedIds,
              title: document.getElementById('mgr-task-title').value,
              deadline: document.getElementById('mgr-task-deadline').value,
              priority: document.getElementById('mgr-task-priority').value,
              description: document.getElementById('mgr-task-desc').value
            }
          });
          state.showManagerDirectTaskForm = false;
          showToast(res.message || `Task assigned to ${selectedIds.length} Employee(s).`, 'success');
          await loadDashboard();
        } catch (err) {
          showToast(err.message, 'error');
        }
      });
    }
  }

  // ---- C. Employee Tasks Panel ----
  function renderEmployeeTasksPanel(d) {
    const tasks = d.tasks || [];
    const curId = d.currentUser.id;

    const taskCardsHtml = tasks.map((t) => {
      const isSubmitted = t.status === 'Submitted by Employee';
      const isVerified = t.status === 'Verified Done';
      const isLocked = isSubmitted || isVerified;

      return `
        <div class="p-4 sm:p-5 rounded-xl border ${isVerified ? 'border-emerald-200 bg-emerald-50/30' : 'border-borderSubtle bg-alabaster/40'}">
          <div class="flex flex-wrap items-start justify-between gap-2">
            <div>
              <div class="flex items-center gap-2">
                <span class="font-mono-num text-[11px] font-bold text-tealPrimary">${escapeHtml(t.taskId)}</span>
                ${getPriorityBadge(t.priority)}
              </div>
              <h3 class="font-heading text-base font-bold text-charcoal mt-1">${escapeHtml(t.title)}</h3>
            </div>
            ${getStatusBadge(t.status, 'Employee')}
          </div>

          <p class="text-xs text-neutral-600 mt-2 leading-relaxed">${escapeHtml(t.description || 'No additional instructions.')}</p>

          <div class="mt-3 flex flex-wrap items-center justify-between gap-2 text-xs text-neutral-600">
            <span>Assigned By: <strong class="text-charcoal">${escapeHtml(t.assignedByName)}</strong></span>
            <span class="font-mono-num text-[11px] text-neutral-500">Deadline: ${escapeHtml(t.deadline)}</span>
          </div>
          ${(t.assignedToNames && t.assignedToNames.length > 1)
            ? `<div class="mt-1.5 text-[11px] text-neutral-500">Assigned team: <span class="font-medium text-tealPrimary">${escapeHtml(t.assignedToNames.join(', '))}</span></div>`
            : ''}

          <!-- Progress Slider & Stepper -->
          <div class="mt-4 pt-3.5 border-t border-borderSubtle/70">
            <div class="flex items-center justify-between text-xs mb-2">
              <span class="font-semibold text-neutral-600">Completion Progress</span>
              <span id="emp-prog-label-${escapeHtml(t.taskId)}" class="font-mono-num font-bold text-tealPrimary">${t.progressPercent}%</span>
            </div>

            <div class="flex items-center gap-2.5">
              <button type="button" data-step-task="${escapeHtml(t.taskId)}" data-step-delta="-10" ${isLocked ? 'disabled' : ''}
                class="emp-step-btn w-7 h-7 rounded-md border border-borderSubtle bg-white hover:bg-mintTint/50 disabled:opacity-40 disabled:cursor-not-allowed font-mono-num text-xs font-bold transition">-</button>
              <input type="range" min="0" max="100" step="5" value="${t.progressPercent}"
                data-slider-task="${escapeHtml(t.taskId)}" ${isLocked ? 'disabled' : ''}
                class="ems-slider emp-progress-slider flex-1" />
              <button type="button" data-step-task="${escapeHtml(t.taskId)}" data-step-delta="10" ${isLocked ? 'disabled' : ''}
                class="emp-step-btn w-7 h-7 rounded-md border border-borderSubtle bg-white hover:bg-mintTint/50 disabled:opacity-40 disabled:cursor-not-allowed font-mono-num text-xs font-bold transition">+</button>
            </div>

            <div class="mt-3.5 flex flex-wrap items-center justify-end gap-2">
              <button type="button" data-update-prog-task="${escapeHtml(t.taskId)}" ${isLocked ? 'disabled' : ''}
                class="emp-update-prog-btn px-3.5 py-2 rounded-lg border border-borderSubtle bg-white hover:bg-mintTint/40 disabled:opacity-45 disabled:cursor-not-allowed text-xs font-semibold text-charcoal transition">
                Update Progress
              </button>

              <button type="button" data-mark-done-task="${escapeHtml(t.taskId)}" ${isLocked ? 'disabled' : ''}
                class="emp-mark-done-btn px-4 py-2 rounded-lg ${isLocked ? 'bg-slate-200 text-slate-500 cursor-not-allowed' : 'bg-tealPrimary hover:bg-tealHover text-white shadow-sm'} text-xs font-semibold transition flex items-center gap-1.5">
                <svg class="w-3.5 h-3.5" fill="none" stroke="currentColor" stroke-width="2.5" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" d="M5 13l4 4L19 7"/></svg>
                <span>${isVerified ? 'Verified Done' : isSubmitted ? 'Submitted for Review' : 'Mark as Done'}</span>
              </button>
            </div>
          </div>
        </div>
      `;
    }).join('');

    el.tasksPanel.innerHTML = `
      <div class="ems-card p-5 sm:p-6">
        <div class="flex items-center justify-between mb-4">
          <div>
            <h2 class="font-heading text-lg font-bold text-charcoal">My Assigned Tasks Workspace</h2>
            <p class="text-xs text-neutral-500 mt-0.5">Report progress % live or mark completed tasks for Manager review</p>
          </div>
          <span class="font-mono-num text-xs font-semibold px-2.5 py-1 rounded-lg bg-alabaster border border-borderSubtle">${tasks.length} Tasks</span>
        </div>

        <div class="space-y-4">
          ${taskCardsHtml || renderEmptyTaskState('No tasks assigned yet', 'Tasks delegated to you by your Manager will appear here.')}
        </div>
      </div>
    `;

    // Live slider preview
    el.tasksPanel.querySelectorAll('.emp-progress-slider').forEach((slider) => {
      slider.addEventListener('input', () => {
        const taskId = slider.dataset.sliderTask;
        const lbl = document.getElementById(`emp-prog-label-${taskId}`);
        if (lbl) lbl.textContent = `${slider.value}%`;
      });
    });

    // Stepper -10 / +10 buttons
    el.tasksPanel.querySelectorAll('.emp-step-btn').forEach((btn) => {
      btn.addEventListener('click', () => {
        const taskId = btn.dataset.stepTask;
        const delta = parseInt(btn.dataset.stepDelta, 10);
        const slider = el.tasksPanel.querySelector(`[data-slider-task="${taskId}"]`);
        const lbl = document.getElementById(`emp-prog-label-${taskId}`);
        if (slider && !slider.disabled) {
          const next = Math.max(0, Math.min(100, parseInt(slider.value, 10) + delta));
          slider.value = String(next);
          if (lbl) lbl.textContent = `${next}%`;
        }
      });
    });

    // Update Progress button
    el.tasksPanel.querySelectorAll('.emp-update-prog-btn').forEach((btn) => {
      btn.addEventListener('click', async () => {
        const taskId = btn.dataset.updateProgTask;
        const slider = el.tasksPanel.querySelector(`[data-slider-task="${taskId}"]`);
        const progressPercent = slider ? parseInt(slider.value, 10) : 0;
        try {
          await apiRequest('/api/tasks/update', {
            method: 'POST',
            body: {
              requesterId: curId,
              requesterRole: 'Employee',
              taskId,
              progressPercent
            }
          });
          showToast(`Progress for ${taskId} updated to ${progressPercent}%.`, 'success');
          await loadDashboard();
        } catch (err) {
          showToast(err.message, 'error');
        }
      });
    });

    // Mark as Done button
    el.tasksPanel.querySelectorAll('.emp-mark-done-btn').forEach((btn) => {
      btn.addEventListener('click', async () => {
        const taskId = btn.dataset.markDoneTask;
        btn.disabled = true;
        try {
          await apiRequest('/api/tasks/update', {
            method: 'POST',
            body: {
              requesterId: curId,
              requesterRole: 'Employee',
              taskId,
              action: 'submit'
            }
          });
          showToast(`Task ${taskId} submitted for Manager Review!`, 'success');
          await loadDashboard();
        } catch (err) {
          btn.disabled = false;
          showToast(err.message, 'error');
        }
      });
    });
  }

  // ==========================================================================
  // Modals: Add User & Confirm Delete
  // ==========================================================================

  function openAddUserModal() {
    if (!state.dashboard || !state.dashboard.currentUser) return;
    const role = state.dashboard.currentUser.role;

    el.addUserForm.reset();
    el.addPassword.value = 'emp123';

    if (role === 'Manager') {
      el.addModalTitle.textContent = 'Add New Employee';
      el.addModalSubtitle.textContent = 'Manager RBAC restricts account creation to Employees only';
      el.addRole.innerHTML = '<option value="Employee">Employee</option>';
      el.addRole.value = 'Employee';
      el.addDepartment.value = state.dashboard.currentUser.department || 'Engineering';
    } else {
      el.addModalTitle.textContent = 'Add Organization Member';
      el.addModalSubtitle.textContent = 'Create a new Manager or Employee persisted in users.csv';
      el.addRole.innerHTML = '<option value="Employee">Employee</option><option value="Manager">Manager</option>';
    }

    el.addUserModal.classList.remove('hidden');
    el.addUserModal.classList.add('flex');
    el.addName.focus();
  }

  function closeAddUserModal() {
    el.addUserModal.classList.add('hidden');
    el.addUserModal.classList.remove('flex');
  }

  function openConfirmDeleteModal(target) {
    state.pendingDeleteUser = target;
    el.confirmDeleteText.textContent = `Are you sure you want to remove ${target.role} "${target.name}" (${target.id}) from the organization?`;
    el.confirmDeleteModal.classList.remove('hidden');
    el.confirmDeleteModal.classList.add('flex');
  }

  function closeConfirmDeleteModal() {
    state.pendingDeleteUser = null;
    el.confirmDeleteModal.classList.add('hidden');
    el.confirmDeleteModal.classList.remove('flex');
  }

  // ==========================================================================
  // Global Event Bindings & Initialization
  // ==========================================================================

  function bindEvents() {
    // Role tabs on Login screen
    document.querySelectorAll('.role-tab').forEach((btn) => {
      btn.addEventListener('click', () => selectLoginRole(btn.dataset.roleTab));
    });

    // Password visibility toggle
    el.togglePasswordBtn.addEventListener('click', () => {
      const isHidden = el.loginPassword.type === 'password';
      el.loginPassword.type = isHidden ? 'text' : 'password';
      el.eyeOpenIcon.classList.toggle('hidden', isHidden);
      el.eyeClosedIcon.classList.toggle('hidden', !isHidden);
    });

    // Login form submit
    el.loginForm.addEventListener('submit', async (e) => {
      e.preventDefault();
      el.loginError.classList.add('hidden');
      try {
        await performLogin(
          el.loginEmail.value.trim(),
          el.loginPassword.value,
          state.selectedLoginRole
        );
      } catch (err) {
        el.loginError.textContent = err.message;
        el.loginError.classList.remove('hidden');
      }
    });

    // Sign Out
    el.signoutBtn.addEventListener('click', async () => {
      if (state.session && state.session.user) {
        const u = state.session.user;
        try {
          await apiRequest('/api/logout', {
            method: 'POST',
            body: { userId: u.id, name: u.name, role: u.role }
          });
        } catch (_) {
          // Proceed with local sign-out even if server request fails
        }
      }
      removeStoredSession();
      state.session = null;
      state.dashboard = null;
      state.activeWorkspace = 'dashboard';
      state.activityLogs = [];
      state.logsSearchQuery = '';
      closeMobileSidebar();
      showLoginView();
      showToast('Signed out cleanly.', 'info');
    });

    // Head-only Activity Logs Navigation
    el.navActivityLogsBtn.addEventListener('click', async () => {
      if (!state.dashboard || !state.dashboard.currentUser || state.dashboard.currentUser.role !== 'Head') {
        return;
      }
      state.activeWorkspace = 'logs';
      syncWorkspaceView();
      closeMobileSidebar();
      try {
        await loadActivityLogs();
      } catch (err) {
        showToast(err.message, 'error');
      }
    });

    // Standard Workspace Navigation Links return to Dashboard view
    document.querySelectorAll('[data-nav-link]').forEach((link) => {
      link.addEventListener('click', () => {
        if (state.activeWorkspace !== 'dashboard') {
          state.activeWorkspace = 'dashboard';
          syncWorkspaceView();
        }
        closeMobileSidebar();
      });
    });

    // Refresh Dashboard (and Activity Logs if active)
    el.refreshBtn.addEventListener('click', async () => {
      try {
        await loadDashboard();
        if (state.activeWorkspace === 'logs') {
          await loadActivityLogs();
        }
        showToast('Synchronized with C++ backend.', 'info');
      } catch (err) {
        showToast(err.message, 'error');
      }
    });

    // Header Add User Button
    el.headerAddUserBtn.addEventListener('click', openAddUserModal);

    // Add User Modal Controls
    el.closeAddModalBtn.addEventListener('click', closeAddUserModal);
    el.cancelAddModalBtn.addEventListener('click', closeAddUserModal);
    el.addUserModal.addEventListener('click', (e) => {
      if (e.target === el.addUserModal) closeAddUserModal();
    });

    el.addUserForm.addEventListener('submit', async (e) => {
      e.preventDefault();
      const cur = state.dashboard.currentUser;
      try {
        const res = await apiRequest('/api/users/add', {
          method: 'POST',
          body: {
            requesterId: cur.id,
            requesterRole: cur.role,
            name: el.addName.value.trim(),
            email: el.addEmail.value.trim(),
            password: el.addPassword.value,
            role: el.addRole.value,
            department: el.addDepartment.value.trim(),
            designation: el.addDesignation.value.trim(),
            salary: Number(el.addSalary.value || 0)
          }
        });
        closeAddUserModal();
        showToast(`Added ${res.user.name} (${res.user.id}) as ${res.user.role}.`, 'success');
        await loadDashboard();
      } catch (err) {
        showToast(err.message, 'error');
      }
    });

    // Confirm Delete Modal Controls
    el.cancelDeleteBtn.addEventListener('click', closeConfirmDeleteModal);
    el.confirmDeleteModal.addEventListener('click', (e) => {
      if (e.target === el.confirmDeleteModal) closeConfirmDeleteModal();
    });
    el.confirmDeleteBtn.addEventListener('click', async () => {
      if (!state.pendingDeleteUser || !state.dashboard) return;
      const cur = state.dashboard.currentUser;
      const target = state.pendingDeleteUser;
      try {
        const res = await apiRequest('/api/users/delete', {
          method: 'POST',
          body: {
            requesterId: cur.id,
            requesterRole: cur.role,
            targetUserId: target.id
          }
        });
        closeConfirmDeleteModal();
        showToast(res.message || `Removed ${target.name}.`, 'success');
        await loadDashboard();
      } catch (err) {
        closeConfirmDeleteModal();
        showToast(err.message, 'error');
      }
    });

    // Mobile Sidebar Toggle
    function openMobileSidebar() {
      el.sidebar.classList.remove('-translate-x-full');
      el.sidebarBackdrop.classList.remove('hidden');
    }
    function closeMobileSidebar() {
      el.sidebar.classList.add('-translate-x-full');
      el.sidebarBackdrop.classList.add('hidden');
    }
    el.openSidebarBtn.addEventListener('click', openMobileSidebar);
    el.closeSidebarBtn.addEventListener('click', closeMobileSidebar);
    el.sidebarBackdrop.addEventListener('click', closeMobileSidebar);
  }

  async function init() {
    cacheDomElements();
    bindEvents();
    const saved = readStoredSession();
    if (saved && saved.user) {
      state.session = saved;
      try {
        await loadDashboard();
        showAppView();
        return;
      } catch (_) {
        removeStoredSession();
        state.session = null;
      }
    }
    showLoginView();
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
