/* Shim <clib/exec_protos.h>: exec.library, NDK signatures.
 * Implemented in linux/shim/src/shim_exec.c on POSIX threads. */
#ifndef CLIB_EXEC_PROTOS_H
#define CLIB_EXEC_PROTOS_H
#include <exec/exec.h>

/* Libraries */
struct Library *OpenLibrary(CONST_STRPTR libName, ULONG version);
void            CloseLibrary(struct Library *library);

/* Memory */
APTR            AllocMem(ULONG byteSize, ULONG requirements);
void            FreeMem(APTR memoryBlock, ULONG byteSize);
APTR            AllocVec(ULONG byteSize, ULONG requirements);
void            FreeVec(APTR memoryBlock);
ULONG           AvailMem(ULONG requirements);

/* Lists (NewList is amiga.lib on the Amiga) */
void            NewList(struct List *list);
void            Insert(struct List *list, struct Node *node,
                       struct Node *pred);
void            AddHead(struct List *list, struct Node *node);
void            AddTail(struct List *list, struct Node *node);
void            Remove(struct Node *node);
struct Node    *RemHead(struct List *list);
struct Node    *RemTail(struct List *list);
void            Enqueue(struct List *list, struct Node *node);
struct Node    *FindName(struct List *list, CONST_STRPTR name);

/* Tasks and signals */
struct Task    *FindTask(CONST_STRPTR name);
BYTE            AllocSignal(LONG signalNum);
void            FreeSignal(LONG signalNum);
ULONG           SetSignal(ULONG newSignals, ULONG signalSet);
void            Signal(struct Task *task, ULONG signalSet);
ULONG           Wait(ULONG signalSet);
void            Forbid(void);
void            Permit(void);

/* Message ports */
struct MsgPort *CreateMsgPort(void);
void            DeleteMsgPort(struct MsgPort *port);
void            PutMsg(struct MsgPort *port, struct Message *message);
struct Message *GetMsg(struct MsgPort *port);
void            ReplyMsg(struct Message *message);
struct Message *WaitPort(struct MsgPort *port);
#endif
