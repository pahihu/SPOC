#ifndef SPOC_TREEFIX_H
#define SPOC_TREEFIX_H

#include "Tree.h"

tTree mArrayFromExprList(tTree dimensions, tTree element_type);
tTree mTableElementFromExprList(tTree entries, tPosition position, int scope);
tTree CatFieldList(tTree first, tTree suffix);

#endif
