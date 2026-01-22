const API = {
    getToken() {
        return localStorage.getItem('token');
    },

    async request(endpoint, options = {}) {
        const token = this.getToken();
        const headers = {
            'Content-Type': 'application/json',
            ...options.headers
        };

        if (token) {
            headers['Authorization'] = 'Bearer ' + token;
        }

        try {
            const response = await fetch(endpoint, {
                ...options,
                headers
            });

            if (response.status === 401) {
                localStorage.removeItem('token');
                localStorage.removeItem('user');
                window.location.href = 'index.html';
                return { error: 'Unauthorized' };
            }

            if (response.status === 204) {
                return { success: true };
            }

            const data = await response.json();
            return data;
        } catch (error) {
            console.error('API Error:', error);
            return { error: error.message };
        }
    },

    async get(endpoint) {
        return this.request(endpoint, { method: 'GET' });
    },

    async post(endpoint, data) {
        return this.request(endpoint, {
            method: 'POST',
            body: JSON.stringify(data)
        });
    },

    async put(endpoint, data) {
        return this.request(endpoint, {
            method: 'PUT',
            body: JSON.stringify(data)
        });
    },

    async delete(endpoint, data = null) {
        const options = { method: 'DELETE' };
        if (data) {
            options.body = JSON.stringify(data);
        }
        return this.request(endpoint, options);
    },

    async login(lastName, firstName, middleName, password) {
        return this.post('/api/login', {
            last_name: lastName,
            first_name: firstName,
            middle_name: middleName || '',
            password: password
        });
    },

    async register(lastName, firstName, middleName, password) {
        return this.post('/api/register', {
            last_name: lastName,
            first_name: firstName,
            middle_name: middleName || '',
            password: password,
            role: 'user'
        });
    },

    async getMe() {
        return this.get('/api/me');
    },

    async getStats() {
        return this.get('/api/stats');
    },

    async getIncidents() {
        return this.get('/api/incidents');
    },

    async createIncident(data) {
        return this.post('/api/incidents', data);
    },

    async updateIncident(data) {
        return this.put('/api/incidents', data);
    },

    async deleteIncident(id) {
        return this.delete('/api/incidents', { id: id });
    },

    async getAssets() {
        return this.get('/api/assets');
    },

    async createAsset(data) {
        return this.post('/api/assets', data);
    },

    async updateAsset(data) {
        return this.put('/api/assets', data);
    },

    async deleteAsset(id) {
        return this.delete('/api/assets', { id: id });
    },

    async getUsers() {
        return this.get('/api/users');
    },

    async deleteUser(id) {
        return this.delete('/api/users', { id: id });
    },

    async getReports() {
        return this.get('/api/reports');
    },

    async createReport(data) {
        return this.post('/api/reports', data);
    },

    async deleteReport(id) {
        return this.delete('/api/reports', { id: id });
    },

    async getAuditLogs() {
        return this.get('/api/audit-logs');
    }
};
