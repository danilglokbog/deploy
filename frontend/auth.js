const Auth = {
    async login(lastName, firstName, middleName, password) {
        const result = await API.login(lastName, firstName, middleName, password);
        
        if (result.success && result.token) {
            localStorage.setItem('token', result.token);
            localStorage.setItem('user', JSON.stringify({
                id: result.user_id,
                lastName: result.last_name,
                firstName: result.first_name,
                middleName: result.middle_name || '',
                role: result.role
            }));
            return { success: true };
        }
        
        return { success: false, error: result.error || 'Ошибка входа' };
    },

    async register(lastName, firstName, middleName, password) {
        const result = await API.register(lastName, firstName, middleName, password);
        
        if (result.success) {
            return { success: true };
        }
        
        return { success: false, error: result.error || 'Ошибка регистрации' };
    },

    logout() {
        localStorage.removeItem('token');
        localStorage.removeItem('user');
        window.location.href = 'index.html';
    },

    isAuthenticated() {
        return !!localStorage.getItem('token');
    },

    getUser() {
        const user = localStorage.getItem('user');
        if (!user) return null;
        try {
            return JSON.parse(user);
        } catch (e) {
            return null;
        }
    },

    getUserFIO() {
        const user = this.getUser();
        if (!user) return '';
        
        let fio = '';
        if (user.lastName) fio += user.lastName;
        if (user.firstName) fio += ' ' + user.firstName;
        if (user.middleName) fio += ' ' + user.middleName;
        return fio.trim();
    },

    getUserInitials() {
        const user = this.getUser();
        if (!user || !user.lastName) return 'U';
        return user.lastName.charAt(0).toUpperCase();
    },

    getToken() {
        return localStorage.getItem('token');
    },

    isAdmin() {
        const user = this.getUser();
        return user && user.role === 'admin';
    },

    requireAuth() {
        if (!this.isAuthenticated()) {
            window.location.href = 'index.html';
            return false;
        }
        return true;
    }
};
