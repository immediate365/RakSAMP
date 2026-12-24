// Answers the login challenge a server sends in ID_AUTH_KEY. szKey gets 40 hex digits.
void CalcAuthKey(const char *szChallenge, char (&szKey)[41]);
