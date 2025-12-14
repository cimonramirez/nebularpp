#include <YSI_Coding\y_hooks>

forward OnPlayerRespawn(playerid);
forward OnPlayerDie(playerid, weaponid);

forward TriggerPlayerDeath(playerid, killerid, weaponid);

stock Send911Message(receiver, colour, message[])
{
	foreach(new i : Player)
	{
	    if(GetPlayerFaction(i) == receiver)
	  	{
			SendClientMessage(i, colour, message);
	  	}
	}
	return 1;
}

stock OnPlayerWounded(playerid, issuerid, weaponid)
{
	if(IsPlayerInAnyVehicle(playerid) && DeathData[playerid][death_iswounded] == false)
	{
		RemovePlayerFromVehicle(playerid);
	}

	DeathData[playerid][death_iswounded] = true;
	DeathData[playerid][death_issuerid] = issuerid;

	DeathData[playerid][death_injuries]++;
	
	ApplyAnimation(playerid, "SWEET", "null", 0.0, 0, 0, 0, 0, 0);

	SetPlayerHealth(playerid, 1.0);

	ApplyAnimation(playerid, "SWEET", "Sweet_injuredloop", 4.1, 0, 1, 1, 1, 0, 1);

	if(DeathData[playerid][death_alert2] == false)
	{
		DeathData[playerid][death_canaccept] = true;
		DeathData[playerid][death_alert2] = true;

		if(DeathData[playerid][death_onwounded] != -1) { KillTimer(DeathData[playerid][death_onwounded]); }

		SendClientMessage(playerid, ORANGE, "NOTICE: You have just died, type /acceptdeath or wait 60 seconds to respawn.");
	}
	return 0;
}

stock ProcessPlayerDeath(playerid, killerid)
{
	if(killerid != INVALID_PLAYER_ID && killerid != playerid)
	{
		SetPlayerScore(killerid, GetPlayerScore(killerid) + 1);
		SetPlayerStats(killerid, STATS_TYPE_KILLS, GetPlayerStats(killerid, STATS_TYPE_KILLS) + 1);

		if(GetPlayerJob(playerid) == CIVILIAN_JOB && GetPlayerWantedLevel(playerid) >= 4)
		{
			if(GetPlayerFaction(killerid) == FACTION_POLICE || GetPlayerFaction(killerid) == FACTION_CIA || GetPlayerFaction(killerid) == FACTION_ARMY)
			{
				new string[144], officer[24], offender[24];
				GetPlayerName(killerid, officer, sizeof(officer));
				GetPlayerName(playerid, offender, sizeof(offender));

				format(string, sizeof(string), "RADIO(/r): %s %s (%i) has just taken down Suspect %s (%i) at: %s", ReturnPlayerJob(killerid), officer, killerid, offender, playerid, ReturnPlayerLocation(killerid));
				PoliceRadio(ORANGE, string);

				SetPlayerStats(killerid, STATS_TYPE_TAKEDOWNS, GetPlayerStats(killerid, STATS_TYPE_TAKEDOWNS) + 1);
			}
		}
	}

	SetPlayerScore(playerid, GetPlayerScore(playerid) - 1);
	SetPlayerStats(playerid, STATS_TYPE_DEATHS, GetPlayerStats(playerid, STATS_TYPE_DEATHS) + 1);

	new skin = GetPlayerSkin(playerid);
	SetPlayerSkinEx(playerid, skin);

	new hunger = (random(20) + 80), thirst = (random(20) + 80);
	SetPlayerHunger(playerid, hunger);
	SetPlayerThirst(playerid, thirst);
					
	SetPlayerSkin(playerid, GetPlayerSkinEx(playerid));

	if(!GetPlayerVIP(playerid))
	{
		ResetPlayerWeapons(playerid);

		SetPlayerArmourEx(playerid, 0.0);
		SetPlayerArmour(playerid, GetPlayerArmourEx(playerid));
	}
	else
	{
		SetPlayerArmourEx(playerid, 100.0);
		SetPlayerArmour(playerid, GetPlayerArmourEx(playerid));
	}
					
	SetPlayerHealthEx(playerid, 100.0);
	SetPlayerHealth(playerid, GetPlayerHealthEx(playerid));

	if(GetPlayerJob(playerid) == CIVILIAN_JOB)
	{
		SetPlayerWantedLevelEx(playerid, 0);
	}
	else
	{
		SetPlayerColourEx(playerid, GetPlayerJob(playerid));
	}
	return SpawnAtHospital(playerid);
}

stock ResetPlayerInjuries(playerid)
{
	if(DeathData[playerid][death_iswounded] == true)
	{
		DeathData[playerid][death_iswounded] = false;
		DeathData[playerid][death_issuerid] = INVALID_PLAYER_ID;
		DeathData[playerid][death_injuries] = 0;
		ClearAnimations(playerid);
	}
	return 1;
}

hook OnPlayerConnect(playerid)
{
	if(!IsPlayerNPC(playerid))
	{
		DeathData[playerid][death_issuerid] = INVALID_PLAYER_ID;
		DeathData[playerid][death_injuries] = 0;

		DeathData[playerid][death_civkills] = 0;
		DeathData[playerid][death_lawkills] = 0;
		DeathData[playerid][death_emskills] = 0;
		DeathData[playerid][death_teamkills] = 0;

		DeathData[playerid][death_iswounded] = false;
		DeathData[playerid][death_canaccept] = false;
		DeathData[playerid][death_alert1] = false;
		DeathData[playerid][death_alert2] = false;
	}
	return 1;
}

// ---------- weapon config -----------------------
public OnPlayerDamage(&playerid, &Float:amount, &issuerid, &WEAPON:weapon, &bodypart)
{
    #if defined WepConf_OnPlayerDamage
        WepConf_OnPlayerDamage(playerid, amount, issuerid, weapon, bodypart);
    #endif
	
	if(!IsPlayerNPC(playerid) && !IsPlayerNPC(issuerid))
	{
		// Solo procesar si el da�o viene de otro jugador
		if(issuerid != INVALID_PLAYER_ID)
		{
			// Manejo especial para disparos en la cabeza
			if(bodypart == 9) 
			{
				new Float:armour, Float:health;
				GetPlayerArmour(playerid, armour);
				GetPlayerHealth(playerid, health);
				
				// 60% vida, 40% chaleco del da�o aumentado
				new Float:healthDamage = amount * 0.6;
				new Float:armourDamage = amount * 0.4;
				
				// Aplicar da�o
				SetPlayerArmour(playerid, armour - armourDamage);
				SetPlayerHealth(playerid, health - healthDamage);
			}
		}
	}

    if(IsAndroidPlayer(issuerid) == true)
    {
        return 1;
    }
    
    return 1;
}

#if defined _ALS_OnPlayerDamage
    #undef OnPlayerDamage
#else
    #define _ALS_OnPlayerDamage
#endif
#define OnPlayerDamage WepConf_OnPlayerDamage

public TriggerPlayerDeath(playerid, killerid, weaponid)//Do not hook
{
	DeathData[playerid][death_injuries] = 4;
	return OnPlayerWounded(playerid, killerid, weaponid);
}

public OnPlayerDie(playerid, weaponid)//Do not hook
{
	DeathData[playerid][death_onwounded] = -1;
	DeathData[playerid][death_injuries] = 4;
	return OnPlayerWounded(playerid, DeathData[playerid][death_issuerid], weaponid);
}

public OnPlayerRespawn(playerid)//Do not hook
{
	ProcessPlayerDeath(playerid, DeathData[playerid][death_issuerid]);

	DeathData[playerid][death_ondeath] = -1;
	DeathData[playerid][death_iswounded] = false;
	DeathData[playerid][death_issuerid] = INVALID_PLAYER_ID;
	DeathData[playerid][death_injuries] = 0;
	TogglePlayerControllable(playerid, 1);
	return SpawnAtHospital(playerid);
}

CMD:aceptarmuerte(playerid, params[])
{
	if(DeathData[playerid][death_canaccept] == true)
	{
		DeathData[playerid][death_canaccept] = false;

		if(DeathData[playerid][death_ondeath] != -1) { KillTimer(DeathData[playerid][death_ondeath]); }
		return OnPlayerRespawn(playerid);
	}
	return SendClientMessage(playerid, RED, "ERROR: You can only use this command when you die.");
}

CMD:llamar911(playerid, params[])
{
	new Float:pos[3], department[6], message[100], receiver, string[144], name[24];
    GetPlayerName(playerid, name, sizeof(name));
    GetPlayerPos(playerid, pos[0], pos[1], pos[2]);

    if(sscanf(params, "s[6]s[100]", department, message)) return SendClientMessage(playerid, RED, "USAGE: /call911 [department] [message]");
    if(strlen(message) < 3 || strlen(message) > 100) return SendClientMessage(playerid, RED, "ERROR: Your message must be from 3-100 characters.");

    if(!strcmp(department, "sapd", true))
	{
		receiver = FACTION_POLICE;
	}
    else if(!strcmp(department, "medico", true))
	{
		receiver = EMS_JOB;
	}
	else return SendClientMessage(playerid, RED, "ERROR: Invalid department. (Must be: sapd/medico)");

    format(string, sizeof(string), "[911 CALL] %s (%i) just rang in saying: %s", name, playerid, message);
   	Send911Message(receiver, ORANGE, string);
    format(string, sizeof(string), "[CALL LOCATION] %s", ReturnPlayerLocation(playerid));
    Send911Message(receiver, ORANGE, string);
    return SendClientMessage(playerid, YELLOW, "OPERATOR: I have notified the right department, please wait for them to arrive... (Hangs Up)");
}

CMD:heridas(playerid, params[])
{
    new targetid;
	new strings[128];
	new stringe[128];
	new playername[24];
	new targetname[24];
    
    // Si no se proporcionan par�metros, mostrar las heridas propias
    if(isnull(params))
    {
        targetid = playerid;
        
        format(strings, sizeof(strings),
            "Lugar\tImpactos\n\
            Cabeza\t%d\n\
            Torso\t%d\n\
            Brazo derecho\t%d\n\
            Brazo izquierdo\t%d\n\
            Entrepierna\t%d\n\
            Pierna derecha\t%d\n\
            Pierna izquierda\t%d\n\
            Indiferente\t%d",
            DeathData[playerid][wound_Head],
            DeathData[playerid][wound_Torso],
            DeathData[playerid][wound_RightArm],
            DeathData[playerid][wound_LeftArm],
            DeathData[playerid][wound_Groin],
            DeathData[playerid][wound_RightLeg],
            DeathData[playerid][wound_LeftLeg],
            DeathData[playerid][wound_Indifferent]
        );
        
        ShowPlayerDialog(playerid, HERIDAS_DIALOG, DIALOG_STYLE_TABLIST_HEADERS, "Tus heridas", strings, "Cerrar", "");
        return 1;
    }
    
    // Si se proporciona un parametro, intentar obtener el ID del jugador objetivo
    targetid = strval(params);
    
    // Validar el ID del jugador
    if(!IsPlayerConnected(targetid) || targetid == INVALID_PLAYER_ID)
    {
        SendClientMessage(playerid, RED, "Error: Jugador no encontrado o ID inv�lida.");
        return 1;
    }
    
    // Obtener nombres para el di�logo
    GetPlayerName(targetid, targetname, sizeof(targetname));
    GetPlayerName(playerid, playername, sizeof(playername));
    format(stringe, sizeof(stringe), "Heridas de %s", targetname);
    
    format(strings, sizeof(strings),
        "Lugar\tImpactos\n\
        Cabeza\t%d\n\
        Torso\t%d\n\
        Brazo derecho\t%d\n\
        Brazo izquierdo\t%d\n\
        Entrepierna\t%d\n\
        Pierna derecha\t%d\n\
        Pierna izquierda\t%d\n\
        Indiferente\t%d",
        DeathData[targetid][wound_Head],
        DeathData[targetid][wound_Torso],
        DeathData[targetid][wound_RightArm],
        DeathData[targetid][wound_LeftArm],
        DeathData[targetid][wound_Groin],
        DeathData[targetid][wound_RightLeg],
        DeathData[targetid][wound_LeftLeg],
        DeathData[targetid][wound_Indifferent]
    );
    
    ShowPlayerDialog(playerid, HERIDAS_DIALOG, DIALOG_STYLE_TABLIST_HEADERS, stringe, strings, "Cerrar", "");
    
    // Informar al jugador objetivo
    if(targetid != playerid)
    {
        format(strings, sizeof(strings), "%s est� viendo tus heridas.", playername);
        SendClientMessage(targetid, LIGHTBLUE, strings);
    }
    
    return 1;
}