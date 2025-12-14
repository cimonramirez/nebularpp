#include <YSI_Coding\y_hooks>
#include <YSI_Data\y_iterate>

#define MAX_RENTALS 50

enum E_RENTAL_DATA
{
    rentalID,
    Float:rentalX,
    Float:rentalY,
    Float:rentalZ,
    Float:rentalR,
    rentalObject,
    Text3D:rentalLabel
}
new RentalData[MAX_RENTALS][E_RENTAL_DATA];
new Iterator:Rentals<MAX_RENTALS>;

// Enumerador para almacenar datos de alquiler
enum E_PLAYER_RENTAL
{
    bool:rentalActive,
    rentalVehicleID,
    rentalModel,
    rentalTime,
    rentalExpireTime
}
new PlayerRental[MAX_PLAYERS][E_PLAYER_RENTAL];

hook OnPlayerConnect(playerid)
{
    // Resetear datos de alquiler cuando el jugador se conecta
    PlayerRental[playerid][rentalActive] = false;
    PlayerRental[playerid][rentalVehicleID] = INVALID_VEHICLE_ID;
    PlayerRental[playerid][rentalModel] = 0;
    PlayerRental[playerid][rentalTime] = 0;
    PlayerRental[playerid][rentalExpireTime] = 0;
    
    return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
    // Destruir vehículo de alquiler si existe
    if(PlayerRental[playerid][rentalActive] && PlayerRental[playerid][rentalVehicleID] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(PlayerRental[playerid][rentalVehicleID]);
        PlayerRental[playerid][rentalVehicleID] = INVALID_VEHICLE_ID;
        PlayerRental[playerid][rentalActive] = false;
    }
    
    return 1;
}

hook OnPlayerKeyStateChange(playerid, newkeys, oldkeys)
{
    if((newkeys & KEY_CTRL_BACK) && !(oldkeys & KEY_CTRL_BACK))
    {
        if(IsPlayerNearAlquiler(playerid))
        {
            ShowAlquilerDialog(playerid);
            return 1;
        }
    }
    return 1;
}

stock LoadRentals()
{
    new query[128];
    format(query, sizeof(query), "SELECT * FROM `RENTALS`");
    new DBResult:result = db_query@(server_database, query);
    
    if(db_num_rows(result))
    {
        new count = 0;
        for(new i = 0; i < db_num_rows(result); i++)
        {
            new id = db_get_field_assoc_int(result, "RENTAL_ID");
            new Float:x = db_get_field_assoc_float(result, "X");
            new Float:y = db_get_field_assoc_float(result, "Y");
            new Float:z = db_get_field_assoc_float(result, "Z");
            new Float:r = db_get_field_assoc_float(result, "R");

            new idx = Iter_Free(Rentals);
            if(idx != -1)
            {
                RentalData[idx][rentalID] = id;
                RentalData[idx][rentalX] = x;
                RentalData[idx][rentalY] = y;
                RentalData[idx][rentalZ] = z;
                RentalData[idx][rentalR] = r;
                
                RentalData[idx][rentalObject] = CreateDynamicObject(2754, x, y, z, 0.0, 0.0, 0.0);
                RentalData[idx][rentalLabel] = CreateDynamic3DTextLabel("Alquiler de Vehiculos\nPresiona H", 0xFFFFFFFF, x, y, z + 1.0, 10.0);
                
                Iter_Add(Rentals, idx);
                count++;
            }
            db_next_row(result);
        }
    }
    db_free_result@(result);
    return 1;
}

stock IsPlayerNearAlquiler(playerid, Float:range = 3.0)
{
    foreach(new i : Rentals)
    {
        if(IsPlayerInRangeOfPoint(playerid, range, RentalData[i][rentalX], RentalData[i][rentalY], RentalData[i][rentalZ]))
        {
            return 1;
        }
    }
    return 0;
}

stock ShowAlquilerDialog(playerid)
{
    // Verificar si ya tiene un vehículo alquilado
    if(PlayerRental[playerid][rentalActive])
    {
        ShowRentalInfoDialog(playerid);
        return 1;
    }
    
    new string[256];
    format(string, sizeof(string),
        "Tahoma ($1000)\nFaggio ($500)"
    );
    
    ShowPlayerDialog(playerid, DIALOG_ALQUILER, DIALOG_STYLE_LIST, 
        "Alquiler de coches - 30 min", 
        string, 
        "Rentar", "Salir"
    );
    return 1;
}

stock ShowRentalInfoDialog(playerid)
{
    new string[256], minutesLeft;
    
    if(PlayerRental[playerid][rentalActive])
    {
        minutesLeft = (PlayerRental[playerid][rentalExpireTime] - gettime()) / 60;
        if(minutesLeft < 0) minutesLeft = 0;
        
        format(string, sizeof(string),
            "Vehículo rentado: %s\n\
            Tiempo restante: %d minutos",
            (PlayerRental[playerid][rentalModel] == 566) ? "Tahoma" : "Faggio",
            minutesLeft
        );
    }
    else
    {
        format(string, sizeof(string),
            "No tienes ningún vehículo alquilado actualmente.\n\
            \n\
            Puedes alquilar un vehículo desde aquí."
        );
    }
    
    ShowPlayerDialog(playerid, DIALOG_RENTAL_INFO, DIALOG_STYLE_LIST, 
        "Información de Alquiler", 
        string, 
        "Desrentar", "Volver"
    );
    return 1;
}

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    switch(dialogid)
    {
        case DIALOG_ALQUILER:
        {
            if(!response) return 1; // Si presionó "Salir"
            
            // Verificar si ya tiene un vehículo alquilado
            if(PlayerRental[playerid][rentalActive])
            {
                SendClientMessage(playerid, RED, "ERROR: Ya tienes un vehículo alquilado.");
                return 1;
            }
            
            switch(listitem)
            {
                case 0: // Tahoma - $1000
                {
                    if(GetPlayerMoney(playerid) < 1000)
                    {
                        SendClientMessage(playerid, RED, "ERROR: No tienes suficiente dinero. Necesitas 1000 pesos.");
                        return 1;
                    }
                    
                    GivePlayerMoney(playerid, -1000);
                    CreateRentalVehicle(playerid, 566, 30); // 30 minutos
                    SendClientMessage(playerid, 0x00FF00AA, "Has alquilado un Tahoma por 30 minutos por 1000 pesos.");
                }
                case 1: // Faggio - $500
                {
                    if(GetPlayerMoney(playerid) < 500)
                    {
                        SendClientMessage(playerid, RED, "ERROR: No tienes suficiente dinero. Necesitas 500 pesos.");
                        return 1;
                    }
                    
                    GivePlayerMoney(playerid, -500);
                    CreateRentalVehicle(playerid, 462, 30); // 30 minutos
                    SendClientMessage(playerid, 0x00FF00AA, "Has alquilado un Faggio por 30 minutos por 500 pesos.");
                }
            }
            return 1;
        }
        
        case DIALOG_RENTAL_INFO:
        {
            if(!response) // Si presionó "Volver"
            {
                ShowAlquilerDialog(playerid);
                return 1;
            }
            
            // Si presionó "Desrentar"
            if(PlayerRental[playerid][rentalActive])
            {
                DestroyRentalVehicle(playerid);
                SendClientMessage(playerid, 0x00FF00AA, "Has devuelto tu vehículo alquilado.");
            }
            else
            {
                SendClientMessage(playerid, RED, "ERROR: No tienes ningún vehículo alquilado.");
            }
            return 1;
        }
    }
    return 0;
}

stock CreateRentalVehicle(playerid, modelid, minutes)
{
    new Float:x, Float:y, Float:z, Float:angle;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, angle);
    
    // Crear vehículo cerca del jugador
    new vehicleid = CreateVehicle(modelid, x + 3.0, y + 3.0, z, angle, -1, -1, -1);
    PlayerRental[playerid][rentalVehicleID] = vehicleid;
    PlayerRental[playerid][rentalModel] = modelid;
    PlayerRental[playerid][rentalTime] = minutes * 60; // Convertir a segundos
    PlayerRental[playerid][rentalExpireTime] = gettime() + (minutes * 60);
    PlayerRental[playerid][rentalActive] = true;
    
    // Poner al jugador en el vehículo
    PutPlayerInVehicle(playerid, vehicleid, 0);
    
    // Iniciar timer para verificar expiración
    SetTimerEx("CheckRentalExpiration", 60000, true, "i", playerid); // Verificar cada minuto
    
    return vehicleid;
}

stock DestroyRentalVehicle(playerid)
{
    if(PlayerRental[playerid][rentalActive] && PlayerRental[playerid][rentalVehicleID] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(PlayerRental[playerid][rentalVehicleID]);
    }
    
    PlayerRental[playerid][rentalActive] = false;
    PlayerRental[playerid][rentalVehicleID] = INVALID_VEHICLE_ID;
    PlayerRental[playerid][rentalModel] = 0;
    PlayerRental[playerid][rentalTime] = 0;
    PlayerRental[playerid][rentalExpireTime] = 0;
    
    return 1;
}

forward CheckRentalExpiration(playerid);
public CheckRentalExpiration(playerid)
{
    if(!PlayerRental[playerid][rentalActive]) return 0;
    
    if(gettime() >= PlayerRental[playerid][rentalExpireTime])
    {
        // El tiempo ha expirado
        new vehicleid = PlayerRental[playerid][rentalVehicleID];
        
        // Sacar al jugador del vehículo si está en él
        if(GetPlayerVehicleID(playerid) == vehicleid)
        {
            RemovePlayerFromVehicle(playerid);
        }
        
        DestroyRentalVehicle(playerid);
        SendClientMessage(playerid, 0xFF9900AA, "Tu tiempo de alquiler ha expirado. El vehículo ha sido removido.");
    }
    
    return 1;
}

YCMD:alquiler(playerid, params[], help)
{
    if (IsPlayerNearAlquiler(playerid, 3.0))
    {
        ShowAlquilerDialog(playerid);
    }
    else
    {
        SendClientMessage(playerid, RED, "ERROR: No estás cerca del alquiler.");
    }
    return 1;
}

// Comando para forzar la eliminación del alquiler
YCMD:desrentar(playerid, params[], help)
{
    if(!PlayerRental[playerid][rentalActive])
    {
        SendClientMessage(playerid, RED, "ERROR: No tienes ningún vehículo alquilado.");
        return 1;
    }
    
    DestroyRentalVehicle(playerid);
    SendClientMessage(playerid, 0x00FF00AA, "Has devuelto tu vehículo alquilado.");
    return 1;
}

YCMD:crearalquiler(playerid, params[], help)
{
    if(GetPlayerLevel(playerid) < 1) return SendClientMessage(playerid, RED, "ERROR: No tienes permiso para usar este comando.");

    new idx = Iter_Free(Rentals);
    if(idx == -1) return SendClientMessage(playerid, RED, "ERROR: Se ha alcanzado el límite de puntos de alquiler.");

    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);

    new query[256];
    format(query, sizeof(query), "INSERT INTO `RENTALS` (`X`, `Y`, `Z`, `R`, `INTERIOR`, `WORLD`) VALUES ('%f', '%f', '%f', '%f', '%d', '%d')", x, y, z, a, GetPlayerInterior(playerid), GetPlayerVirtualWorld(playerid));
    new DBResult:res = db_query@(server_database, query);
    db_free_result@(res);

    // Obtener el ID insertado
    res = db_query@(server_database, "SELECT last_insert_rowid() as ID");
    new id = 0;
    if(db_num_rows(res))
    {
        id = db_get_field_assoc_int(res, "ID");
    }
    db_free_result@(res);

    RentalData[idx][rentalID] = id;
    RentalData[idx][rentalX] = x;
    RentalData[idx][rentalY] = y;
    RentalData[idx][rentalZ] = z;
    RentalData[idx][rentalR] = a;
    
    RentalData[idx][rentalObject] = CreateDynamicObject(2754, x, y, z - 1.0, 0.0, 0.0, 0.0);
    RentalData[idx][rentalLabel] = CreateDynamic3DTextLabel("Alquiler de Vehiculos\nPresiona H", 0xFFFFFFFF, x, y, z, 10.0);
    
    Iter_Add(Rentals, idx);

    SendClientMessage(playerid, 0x00FF00AA, "Has creado un punto de alquiler correctamente.");
    return 1;
}

YCMD:borraralquiler(playerid, params[], help)
{
    if(GetPlayerLevel(playerid) < 1) return SendClientMessage(playerid, RED, "ERROR: No tienes permiso para usar este comando.");

    new nearestID = -1;
    new Float:maxDist = 5.0;

    foreach(new i : Rentals)
    {
        if(IsPlayerInRangeOfPoint(playerid, maxDist, RentalData[i][rentalX], RentalData[i][rentalY], RentalData[i][rentalZ]))
        {
            if(GetPlayerVirtualWorld(playerid) == GetPlayerVirtualWorld(playerid) && GetPlayerInterior(playerid) == GetPlayerInterior(playerid)) 
            {
               nearestID = i;
               break; 
            }
        }
    }

    if(nearestID != -1)
    {
        new query[128];
        format(query, sizeof(query), "DELETE FROM `RENTALS` WHERE `RENTAL_ID` = '%d'", RentalData[nearestID][rentalID]);
        db_free_result@(db_query@(server_database, query));

        DestroyDynamicObject(RentalData[nearestID][rentalObject]);
        DestroyDynamic3DTextLabel(RentalData[nearestID][rentalLabel]);

        RentalData[nearestID][rentalID] = 0;
        RentalData[nearestID][rentalX] = 0.0;
        RentalData[nearestID][rentalY] = 0.0;
        RentalData[nearestID][rentalZ] = 0.0;
        RentalData[nearestID][rentalR] = 0.0;

        Iter_Remove(Rentals, nearestID);

        SendClientMessage(playerid, 0x00FF00AA, "Has borrado el punto de alquiler más cercano.");
    }
    else
    {
        SendClientMessage(playerid, RED, "ERROR: No hay ningún punto de alquiler cerca.");
    }
    return 1;
}