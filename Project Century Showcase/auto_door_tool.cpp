#include "cbase.h"
#include "auto_door_tool.h"
#include "util.h"
#include "tier0/memdbgon.h"


// Begins Decloration of Class in Source

LINK_ENTITY_TO_CLASS(auto_door, CAutoDoor);

BEGIN_DATADESC(CAutoDoor)
DEFINE_KEYFIELD(open_manual, FIELD_BOOLEAN, "ManualDoor"),
DEFINE_KEYFIELD(modelpath, FIELD_STRING, "model"),
DEFINE_KEYFIELD(doortype, FIELD_INTEGER, "Door_Type"),

DEFINE_THINKFUNC(Start),
DEFINE_THINKFUNC(ManualStart),

DEFINE_FIELD(m_boneFollowers, FIELD_EMBEDDED),

END_DATADESC()

CAutoDoor::CAutoDoor()
{
	m_iDoorState = closed;
}

void CAutoDoor::DoorOpen()
{
	if (m_iDoorState == Open)
		return;

	PlayAnim("opening");
	m_iDoorState = opening;


}

void CAutoDoor::DoorClose()
{
	if (m_iDoorState == closed)
		return;

	PlayAnim("closeing");
	m_iDoorState = closeing;

}

void CAutoDoor::PlayAnim(const char* anim)
{
	// Proper animation control through dynamic_prop
	if (LookupSequence(anim) >= 0)
	{
		BaseClass::PropSetAnim(anim); // This lets CDynamicProp manage the animation
	}
	else
	{
		DevWarning("AutoDoor: Animation %s not found!\n", anim);
	}
}

void CAutoDoor::Spawn()
{
	Precache();
	SetModel(STRING(modelpath));

	CreateBoneFollowers();

	BaseClass::Spawn();

	// Start in open or closed state
	if (start_open)
	{
		PlayAnim("open");
		m_iDoorState = Open;
	}
	else
	{
		PlayAnim("closed");
		m_iDoorState = closed;
	}

	if (open_manual)
	{
		SetContextThink(&CAutoDoor::ManualStart, gpGlobals->curtime + 0.1f, "AutoDoorContext");
	}
	else
	{
		SetContextThink(&CAutoDoor::Start, gpGlobals->curtime + 0.1f, "AutoDoorContext");
	}
}

void CAutoDoor::Precache()
{
	BaseClass::Precache();
	PrecacheModel(STRING(modelpath));
	if (CBaseEntity::PrecacheModel(STRING(modelpath)) == -1)
	{
		Warning("AUTO DOOR: Model %s failed to load!\n", modelpath);
	}
}

void CAutoDoor::Start()
{



	// Handle idle looping animations
	if (m_iDoorState == opening && GetSequenceActivity(GetSequence()) == ACT_IDLE)
	{
		PlayAnim("open");
		m_iDoorState = Open;
	}
	else if (m_iDoorState == closeing && GetSequenceActivity(GetSequence()) == ACT_IDLE)
	{
		PlayAnim("closed");
		m_iDoorState = closed;
	}

	// Player detection
	CBasePlayer* pPlayer = UTIL_GetLocalPlayer();
#ifdef GAME_DLL
	// Fall back to first player if local player is null (e.g., dedicated server)
	if (!pPlayer && gpGlobals->maxClients > 0)
	{
		pPlayer = UTIL_PlayerByIndex(1);
	}
#endif

	if (!pPlayer)
	{
		SetContextThink(&CAutoDoor::Start, gpGlobals->curtime + 0.1f, "AutoDoorContext");
		return;
	}

	Vector playerPos = pPlayer->GetAbsOrigin();
	float distance = (playerPos - GetAbsOrigin()).Length();

	if (distance <= TriggerRadius && (m_iDoorState == closed || m_iDoorState == closeing))
	{
		DoorOpen();
	}
	else if (distance > TriggerRadius && (m_iDoorState == Open || m_iDoorState == opening))
	{
		DoorClose();
	}

	SetContextThink(&CAutoDoor::Start, gpGlobals->curtime + 0.1f, "AutoDoorContext");


}

void CAutoDoor::ManualStart()
{
	// For manual door usage later if needed
}

void CAutoDoor::WarnDoorBlocked(CBaseEntity* pOther)
{
	DevMsg("Door blocked by %s\n", pOther->GetClassname());
}
