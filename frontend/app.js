const App = {
    currentUser: null,

    init() {
        if (!Auth.requireAuth()) {
            return false;
        }
        
        this.currentUser = Auth.getUser();
        
        this.renderUserInfo();
        
        this.setupLogout();
        
        return true;
    },

    renderUserInfo() {
        const userAvatar = document.querySelector('.user-avatar');
        const userName = document.querySelector('.user-details .name');
        const userRole = document.querySelector('.user-details .role');

        if (userAvatar) {
            userAvatar.textContent = Auth.getUserInitials();
        }
        
        if (userName) {
            userName.textContent = Auth.getUserFIO() || 'Пользователь';
        }
        
        if (userRole) {
            userRole.textContent = this.getRoleName(this.currentUser?.role);
        }
    },

    getRoleName(role) {
        const roles = {
            'admin': 'Администратор',
            'analyst': 'Аналитик',
            'manager': 'Руководитель',
            'user': 'Пользователь'
        };
        return roles[role] || role || 'Пользователь';
    },

    setupLogout() {
        const logoutBtn = document.getElementById('logoutBtn');
        if (logoutBtn) {
            logoutBtn.onclick = function(e) {
                e.preventDefault();
                Auth.logout();
            };
        }
    },

    formatDate(dateStr) {
        if (!dateStr) return '-';
        try {
            const date = new Date(dateStr);
            return date.toLocaleDateString('ru-RU', {
                day: '2-digit',
                month: '2-digit',
                year: 'numeric',
                hour: '2-digit',
                minute: '2-digit'
            });
        } catch (e) {
            return dateStr;
        }
    },

    formatShortDate(dateStr) {
        if (!dateStr) return '-';
        try {
            const date = new Date(dateStr);
            return date.toLocaleDateString('ru-RU');
        } catch (e) {
            return dateStr;
        }
    },

    escapeHtml(text) {
        if (!text) return '';
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    },

    getSeverityBadge(severity) {
        const labels = {
            'critical': 'Критический',
            'high': 'Высокий',
            'medium': 'Средний',
            'low': 'Низкий'
        };
        const label = labels[severity] || severity;
        return '<span class="badge badge-' + severity + '">' + this.escapeHtml(label) + '</span>';
    },

    getStatusBadge(status) {
        const labels = {
            'open': 'Открыт',
            'in_progress': 'В работе',
            'resolved': 'Решён',
            'closed': 'Закрыт',
            'active': 'Активен',
            'inactive': 'Неактивен'
        };
        const label = labels[status] || status;
        return '<span class="badge badge-' + status + '">' + this.escapeHtml(label) + '</span>';
    },

    getRoleBadge(role) {
        const label = this.getRoleName(role);
        return '<span class="badge badge-' + role + '">' + this.escapeHtml(label) + '</span>';
    },

    showModal(modalId) {
        const modal = document.getElementById(modalId);
        if (modal) {
            modal.classList.add('active');
        }
    },

    hideModal(modalId) {
        const modal = document.getElementById(modalId);
        if (modal) {
            modal.classList.remove('active');
        }
    },

    showLoading(containerId) {
        const container = document.getElementById(containerId);
        if (container) {
            container.innerHTML = '<div class="loading"><div class="spinner"></div></div>';
        }
    },

    showEmpty(containerId, message) {
        const container = document.getElementById(containerId);
        if (container) {
            container.innerHTML = '<div class="empty-state"><p>' + this.escapeHtml(message) + '</p></div>';
        }
    },

    showError(message) {
        alert(message);
    },

    showSuccess(message) {
        alert(message);
    }
};
