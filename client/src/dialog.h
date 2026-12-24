/*
	Windows for server dialogs (ShowPlayerDialog).
*/

#pragma once

struct stSAMPDialog;

// Shows a dialog, replacing the one that is open. Call from the network thread only.
void ShowServerDialog(const stSAMPDialog &dialog);

// Closes the open dialog without responding.
void CloseServerDialog();
