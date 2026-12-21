#pragma once
#define ROUND_UP_COUNT(n,alignment) (((n)+(alignment)-1)&~((alignment)-1))
