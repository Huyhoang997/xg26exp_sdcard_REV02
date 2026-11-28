#ifndef _DEBUG_H_
#define _DEBUG_H_

#include "stdio.h"


#define ENABLE_ERR_LOGGING    1

#if (ENABLE_ERR_LOGGING == 1)
    #define APP_LOG(...)      printf(__VA_ARGS__)
#else
    #define APP_LOG(...)      ((void)0)

#endif

#endif
