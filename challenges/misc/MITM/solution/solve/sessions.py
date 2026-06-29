class SessionManager:
    def __init__(self):
        self.sessions = {}

    def get_session(self, session_id):
        if session_id in self.sessions:
            return self.sessions.get(session_id)
        return None

    def set_session(self, session_id, session_data):
        self.sessions[session_id] = session_data

    def delete_session(self, session_id):
        if session_id in self.sessions:
            del self.sessions[session_id]

    def has(self, session_id):
        return session_id in self.sessions
