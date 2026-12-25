// This file can be included several times.

#ifndef MACRO_CONFIG_INT
#error "The config macros must be defined"
#define MACRO_CONFIG_INT(Name, ScriptName, Def, Min, Max, Save, Desc) ;
#define MACRO_CONFIG_COL(Name, ScriptName, Def, Save, Desc) ;
#define MACRO_CONFIG_STR(Name, ScriptName, Len, Def, Save, Desc) ;
#endif

// Predictive input (visual only; does not change server input)
MACRO_CONFIG_INT(GcFastInput, gc_fast_input, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Uses input for prediction before the next tick")
MACRO_CONFIG_INT(GcFastInputOffset, gc_fast_input_offset, 200, 0, 1000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Visual prediction offset in tenths of a millisecond")
MACRO_CONFIG_INT(GcFastInputOthers, gc_fast_input_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply fast input to other tees")

// Accept old configs and binds, but save only the unified offset.
MACRO_CONFIG_INT(GcFastInputAmount, gc_fast_input_amount, 20, 1, 100, CFGFLAG_CLIENT, "Legacy Classic offset in milliseconds")
MACRO_CONFIG_INT(GcFastInputMode, gc_fast_input_mode, 0, 0, 1, CFGFLAG_CLIENT, "Select legacy offset source (0 = milliseconds, 1 = hundredths of a tick)")
MACRO_CONFIG_INT(GcFastInputTicks, gc_fast_input_ticks, 100, 0, 200, CFGFLAG_CLIENT, "Legacy Aggressive offset in hundredths of a tick")
