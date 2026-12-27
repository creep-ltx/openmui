#ifndef _MUI_CLASSES_SLAVE_H
#define _MUI_CLASSES_SLAVE_H

/*** Name *******************************************************************/
#define MUIC_Slave "Slave.mui"

/*** Methods ****************************************************************/
#define MUIM_Slave_Cleanup         (MUIB_MUI | 0x00425e72)  /* V20 */
#define MUIM_Slave_Dispatch        (MUIB_MUI | 0x0042361f)  /* V20 */
#define MUIM_Slave_Error           (MUIB_MUI | 0x0042e544)  /* V20 */
#define MUIM_Slave_Setup           (MUIB_MUI | 0x00429faa)  /* V20 */
#define MUIM_Slave_SignalsReceived (MUIB_MUI | 0x0042d21a)  /* V20 */

struct MUIP_Slave_Cleanup { STACKED ULONG MethodID; };
struct MUIP_Slave_Dispatch
{
    STACKED ULONG MethodID;
    STACKED ULONG flags;
    STACKED LONG count;
    /* ... */
};
struct MUIP_Slave_Error { STACKED ULONG MethodID; STACKED Msg FailedDispatch; };
struct MUIP_Slave_Setup { STACKED ULONG MethodID; };
struct MUIP_Slave_SignalsReceived
{
    STACKED ULONG MethodID;
    STACKED ULONG sigmask;
};

/* MUIM_Slave_Dispatch's flags: run it on the slave's process, whoever calls */
#define MUIF_Slave_Delegate_ForceSlave (1 << 0)

/*** Attributes *************************************************************/
#define MUIA_Slave_Application (MUIB_MUI | 0x00427767) /* V20 i.. Object *   */
#define MUIA_Slave_Class       (MUIB_MUI | 0x00420f8c) /* V20 i.. struct IClass * */
#define MUIA_Slave_Object      (MUIB_MUI | 0x004202ab) /* V20 i.. Object *   */

extern const struct __MUIBuiltinClass _MUI_Slave_desc;  /* PRIV */

#endif /* _MUI_CLASSES_SLAVE_H */
