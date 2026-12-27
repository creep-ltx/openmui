#ifndef NUMERICLIST_MCC_H
#define NUMERICLIST_MCC_H
/*
    NumericList.mcc for OpenMUI: a List of numbers. The numbers themselves are
    inserted, not strings; MUIM_List_GetEntry gives a pointer to a LONG.
*/
#define MUIC_NumericList  "NumericList.mcc"
#define NumericListObject MUI_NewObject(MUIC_NumericList

#define MUIA_NumericList_Current 0xAA123220UL /* [ISG] LONG, the active entry's number */

#endif /* NUMERICLIST_MCC_H */
