#pragma once

/*
    Contracts are not quite stable yet,
    but it's still good for us to label
    our contracts in preparation for them.

    And so we delegate that to a
    'PAK_PRE' macro for that purpose.
*/
#if defined(PAK_USE_CONTRACTS) and PAK_USE_CONTRACTS

#define PAK_PRE(condition) pre(condition)

#else

#define PAK_PRE(condition)

#endif
