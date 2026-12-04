// WL_STATES.CPP
//
// Table of all animation states by name. Savegames store the state of each
// actor by name, so they don't depend on where the compiler placed the
// states in memory (which differs between compilers and 32/64-bit builds).

#include "wl_def.h"
#pragma hdrstop

#define STATE(s) extern statetype s;
#include "wl_statelist.h"
#undef STATE

typedef struct
{
    const char *name;
    statetype  *state;
} statename_t;

static const statename_t statenames[] =
{
#define STATE(s) { #s, &s },
#include "wl_statelist.h"
#undef STATE
};

/*
=====================
=
= GetStateName
=
= Returns the name of a state or NULL if it isn't in the table
=
=====================
*/

const char *GetStateName (statetype *state)
{
    for(unsigned i = 0; i < lengthof(statenames); i++)
        if(statenames[i].state == state)
            return statenames[i].name;
    return NULL;
}

/*
=====================
=
= FindState
=
= Returns the state with the given name or NULL if there is no such state
=
=====================
*/

statetype *FindState (const char *name)
{
    for(unsigned i = 0; i < lengthof(statenames); i++)
        if(!strcmp(statenames[i].name, name))
            return statenames[i].state;
    return NULL;
}
