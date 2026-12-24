/*
	Updated to 0.3.7 by P3ti
*/

#include "main.h"

#include <string>

struct stSettings settings;
TiXmlDocument xmlSettings;
const char *g_szConfigFile = "RakSAMPClient.xml";

static void ConfigError(const char *szMessage)
{
	MessageBoxA(NULL, szMessage, "RakSAMP config error", MB_ICONERROR);
	ExitProcess(0);
}

// Missing text leaves the setting as it is. Text that doesn't fit is an error.
template<size_t N> static void CopyText(char (&szDest)[N], const char *szText, const char *szName, std::string &error)
{
	if(!szText)
		return;

	if(strlen(szText) >= N)
		error += std::string("'") + szName + "' is too long.\n";
	else
		strcpy(szDest, szText);
}

// Turns the clientversion setting into the name and protocol number the real client sends.
static void SetClientVersion()
{
	static const struct { const char *szSetting, *szName; } Versions[] =
	{
		{ "0.3.7-R1", "0.3.7" },
		{ "0.3.7-R3-1", "0.3.7-R3" },
		{ "0.3.7-R5-1", "0.3.7-R5" },
		{ "0.3.DL", "0.3.DL-R1" },
	};

	for(int i = 0; i < sizeof(Versions) / sizeof(Versions[0]); i++)
	{
		if(!_stricmp(settings.szClientVersion, Versions[i].szSetting))
			strcpy(settings.szClientVersion, Versions[i].szName);
	}

	// Any other name is sent as it is.
	settings.iNetVersion = !_strnicmp(settings.szClientVersion, "0.3.DL", 6) ? NETGAME_VERSION_DL : NETGAME_VERSION;
}

static bool LoadXmlSettings(const char *szFile, std::string &error)
{
	if(!xmlSettings.LoadFile(szFile))
	{
		error = std::string("Failed to load ") + szFile;
		return false;
	}

	TiXmlElement* rakSAMPElement = xmlSettings.FirstChildElement("RakSAMPClient");
	if(!rakSAMPElement)
	{
		error = std::string(szFile) + " has no <RakSAMPClient> element.";
		xmlSettings.Clear();
		return false;
	}
	else
	{
		// get console
		rakSAMPElement->QueryIntAttribute("console", (int *)&settings.iConsole);

		// get runmode
		rakSAMPElement->QueryIntAttribute("runmode", (int *)&settings.runMode);

		// get autorun
		rakSAMPElement->QueryIntAttribute("autorun", (int *)&settings.iAutorun);

		// get find
		rakSAMPElement->QueryIntAttribute("find", (int *)&settings.iFind);

		// get selected class id
		rakSAMPElement->QueryIntAttribute("select_classid", (int *)&settings.iClassID);

		// get manual spawn
		rakSAMPElement->QueryIntAttribute("manual_spawn", (int *)&settings.iManualSpawn);

		// get print_timestamps
		rakSAMPElement->QueryIntAttribute("print_timestamps", (int *)&settings.iPrintTimestamps);

		// get fps simulation
		rakSAMPElement->QueryIntAttribute("updatestats", (int *)&settings.iUpdateStats);

		// get min simulated fps
		rakSAMPElement->QueryIntAttribute("minfps", (int *)&settings.iMinFPS);

		// get max simulated fps
		rakSAMPElement->QueryIntAttribute("maxfps", (int *)&settings.iMaxFPS);

		// get client version
		strcpy(settings.szClientVersion, "0.3.7");
		CopyText(settings.szClientVersion, rakSAMPElement->Attribute("clientversion"), "clientversion", error);
		SetClientVersion();

		// get chat color
		rakSAMPElement->QueryColorAttribute("chatcolor_rgb",
			(unsigned char *)&settings.bChatColorRed, (unsigned char *)&settings.bChatColorGreen, (unsigned char *)&settings.bChatColorBlue);

		// get client message color
		rakSAMPElement->QueryColorAttribute("clientmsg_rgb",
			(unsigned char *)&settings.bCMsgRed, (unsigned char *)&settings.bCMsgGreen, (unsigned char *)&settings.bCMsgBlue);
		
		// get checkpoint alert color
		rakSAMPElement->QueryColorAttribute("cpalert_rgb",
			(unsigned char *)&settings.bCPAlertRed, (unsigned char *)&settings.bCPAlertGreen, (unsigned char *)&settings.bCPAlertBlue);

		// get followplayer
		CopyText(settings.szFollowingPlayerName, rakSAMPElement->Attribute("followplayer"), "followplayer", error);
		rakSAMPElement->QueryIntAttribute("followplayerwithvehicleid", &settings.iFollowingWithVehicleID);
		rakSAMPElement->QueryFloatAttribute("followXOffset", &settings.fFollowXOffset);
		rakSAMPElement->QueryFloatAttribute("followYOffset", &settings.fFollowYOffset);
		rakSAMPElement->QueryFloatAttribute("followZOffset", &settings.fFollowZOffset);

		// get the first server
		TiXmlElement* serverElement = rakSAMPElement->FirstChildElement("server");
		if(serverElement)
		{
			char *pszAddr = (char *)serverElement->GetText();
			if(pszAddr)
			{
				int iPort = 7777;
				char *pszAddrBak = pszAddr;

				while(*pszAddrBak)
				{
					if(*pszAddrBak == ':')
					{
						*pszAddrBak = 0;
						pszAddrBak++;
						iPort = atoi(pszAddrBak);
					}
					pszAddrBak++;
				}

				CopyText(settings.server.szAddr, pszAddr, "server address", error);
				settings.server.iPort = iPort;
				CopyText(settings.server.szNickname, serverElement->Attribute("nickname"), "nickname", error);
				CopyText(settings.server.szPassword, serverElement->Attribute("password"), "password", error);
			}
		}

		// get intervals
		TiXmlElement* intervalsElement = rakSAMPElement->FirstChildElement("intervals");
		if(intervalsElement)
		{
			intervalsElement->QueryIntAttribute("spam", (int *)&settings.uiSpamInterval);
			intervalsElement->QueryIntAttribute("fakekill", (int *)&settings.uiFakeKillInterval);
			intervalsElement->QueryIntAttribute("lag", (int *)&settings.uiLagInterval);
			intervalsElement->QueryIntAttribute("joinflood", (int *)&settings.uiJoinFloodInterval);
			intervalsElement->QueryIntAttribute("chatflood", (int *)&settings.uiChatFloodInterval);
			intervalsElement->QueryIntAttribute("classflood", (int *)&settings.uiClassFloodInterval);
			intervalsElement->QueryIntAttribute("bulletflood", (int *)&settings.uiBulletFloodInterval);
		}

		// get logging settings
		TiXmlElement* logElement = rakSAMPElement->FirstChildElement("log");
		if(logElement)
		{
			logElement->QueryIntAttribute("objects", (int *)&settings.uiObjectsLogging);
			logElement->QueryIntAttribute("pickups", (int *)&settings.uiPickupsLogging);
			logElement->QueryIntAttribute("textlabels", (int *)&settings.uiTextLabelsLogging);
			logElement->QueryIntAttribute("textdraws", (int *)&settings.uiTextDrawsLogging);
		}

		// get sendrates settings
		TiXmlElement* sendratesElement = rakSAMPElement->FirstChildElement("sendrates");
		if(sendratesElement)
		{
			sendratesElement->QueryIntAttribute("force", (int *)&settings.uiForceCustomSendRates);
			sendratesElement->QueryIntAttribute("onfoot", (int *)&iNetModeNormalOnfootSendRate);
			sendratesElement->QueryIntAttribute("incar", (int *)&iNetModeNormalIncarSendRate);
			sendratesElement->QueryIntAttribute("firing", (int *)&iNetModeFiringSendRate);
			sendratesElement->QueryIntAttribute("multiplier", (int *)&iNetModeSendMultiplier);
		}

		// get normal mode pos
		TiXmlElement* normalPosElement = rakSAMPElement->FirstChildElement("normal_pos");
		if(normalPosElement)
		{
			normalPosElement->QueryVectorAttribute("position", (float *)&settings.fNormalModePos);
			normalPosElement->QueryFloatAttribute("rotation", &settings.fNormalModeRot);
			normalPosElement->QueryIntAttribute("force", (int *)&settings.iNormalModePosForce);
		}

		// get auto run commands
		TiXmlElement* autorunElement = rakSAMPElement->FirstChildElement("autorun");
		if(autorunElement)
		{
			for(int i = 0; i < MAX_AUTORUN_CMDS; i++)
			{
				if(autorunElement)
				{
					settings.autoRunCMDs[i].iExists = 1;
					CopyText(settings.autoRunCMDs[i].szCMD, autorunElement->GetText(), "autorun", error);
					autorunElement = autorunElement->NextSiblingElement("autorun");
				}
				else
					break;
			}
		}

		TiXmlElement* findElement = rakSAMPElement->FirstChildElement("find");
		if(findElement)
		{
			for(int i = 0; i < MAX_FIND_ITEMS; i++)
			{
				if(findElement)
				{
					settings.findItems[i].iExists = 1;
					CopyText(settings.findItems[i].szFind, findElement->Attribute("text"), "find text", error);
					CopyText(settings.findItems[i].szSay, findElement->Attribute("say"), "find say", error);
					findElement->QueryColorAttribute("bk_color",
						(unsigned char *)&settings.findItems[i].bBkRed,
						(unsigned char *)&settings.findItems[i].bBkGreen,
						(unsigned char *)&settings.findItems[i].bBkBlue);
					findElement->QueryColorAttribute("text_color",
						(unsigned char *)&settings.findItems[i].bTextRed,
						(unsigned char *)&settings.findItems[i].bTextGreen,
						(unsigned char *)&settings.findItems[i].bTextBlue);

					findElement = findElement->NextSiblingElement("find");
				}
				else
					break;
			}
		}

		// get teleport locations
		TiXmlElement* teleportElement = rakSAMPElement->FirstChildElement("teleport");
		if(teleportElement)
		{
			for(int i = 0; i < MAX_TELEPORT_ITEMS; i++)
			{
				if(teleportElement)
				{
					settings.TeleportLocations[i].bCreated = 1;

					CopyText(settings.TeleportLocations[i].szName, teleportElement->Attribute("name"), "teleport name", error);
					teleportElement->QueryVectorAttribute("position", (float *)&settings.TeleportLocations[i].fPosition);

					teleportElement = teleportElement->NextSiblingElement("teleport");
				}
				else
					break;
			}
		}
	}

	xmlSettings.Clear();
	return error.empty();
}

static bool LoadConfigFile(std::string &error)
{
	g_szConfigFile = "RakSAMPClient.xml";
	return LoadXmlSettings(g_szConfigFile, error);
}

// Overrides from the command line: -h <host> -p <port> -n <nickname> -z <password>
bool ApplyCommandLine(int argc, char **argv, std::string &error)
{
	for(int i = 1; i < argc; i++)
	{
		if(argv[i][0] != '-' && argv[i][0] != '/')
			continue;

		char *szTarget;
		size_t size;
		char szPort[6];
		char cOption = argv[i][1];
		switch(cOption)
		{
			case 'h': szTarget = settings.server.szAddr; size = sizeof(settings.server.szAddr); break;
			case 'p': szTarget = szPort; size = sizeof(szPort); break;
			case 'n': szTarget = settings.server.szNickname; size = sizeof(settings.server.szNickname); break;
			case 'z': szTarget = settings.server.szPassword; size = sizeof(settings.server.szPassword); break;
			default: continue;
		}

		// The value may be attached (-p7777) or the next argument (-p 7777).
		const char *szValue = &argv[i][2];
		if(!*szValue)
		{
			if(i + 1 >= argc)
			{
				error = std::string("Command line option -") + cOption + " needs a value.";
				return false;
			}
			szValue = argv[++i];
		}

		if(strlen(szValue) >= size)
		{
			error = std::string("Command line option -") + cOption + " is too long.";
			return false;
		}
		strcpy(szTarget, szValue);

		if(cOption == 'p')
		{
			settings.server.iPort = atoi(szPort);
			if(settings.server.iPort < 1 || settings.server.iPort > 65535)
			{
				error = "Command line option -p must be a port from 1 to 65535.";
				return false;
			}
		}
	}

	return true;
}

int LoadSettings()
{
	std::string error;
	if(!LoadConfigFile(error) || !ApplyCommandLine(__argc, __argv, error))
		ConfigError(error.c_str());

	return 1;
}

int ReloadSettings()
{
	// Too big for the stack
	static struct stSettings old;
	old = settings;
	int iOldRates[4] = { iNetModeNormalOnfootSendRate, iNetModeNormalIncarSendRate, iNetModeFiringSendRate, iNetModeSendMultiplier };

	std::string error;
	memset(&settings, 0, sizeof(settings));
	if(!LoadConfigFile(error) || !ApplyCommandLine(__argc, __argv, error))
	{
		settings = old;
		iNetModeNormalOnfootSendRate = iOldRates[0];
		iNetModeNormalIncarSendRate = iOldRates[1];
		iNetModeFiringSendRate = iOldRates[2];
		iNetModeSendMultiplier = iOldRates[3];

		Log("Settings not reloaded, keeping the current ones.");
		size_t start = 0;
		while(start < error.size())
		{
			size_t end = error.find('\n', start);
			if(end == std::string::npos)
				end = error.size();
			if(end > start)
				Log("  %s", error.substr(start, end - start).c_str());
			start = end + 1;
		}
		return 0;
	}

	// Keep the state of the current session
	settings.RCONSocket = old.RCONSocket;
	settings.RCONserver = old.RCONserver;
	settings.RCONclient = old.RCONclient;
	settings.iRCONLoggedIn = old.iRCONLoggedIn;
	memcpy(settings.szRCONPass, old.szRCONPass, sizeof(settings.szRCONPass));
	settings.uiChallange = old.uiChallange;
	settings.fPlayerHealth = old.fPlayerHealth;
	settings.fPlayerArmour = old.fPlayerArmour;
	memcpy(settings.fCurrentPosition, old.fCurrentPosition, sizeof(settings.fCurrentPosition));
	settings.bCurrentWeapon = old.bCurrentWeapon;
	settings.CurrentCheckpoint = old.CurrentCheckpoint;

	Log("Settings reloaded from %s", g_szConfigFile);
	return 1;
}
