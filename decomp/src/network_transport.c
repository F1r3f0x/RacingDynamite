/* Packet transport and result dispatch; historical source boundary and language unknown.
 * Shared state stays with its established owners; see windows_network_transport_c_recovery.md. */
#include "network.h"
#include "geputget.h"

/* Checked saved/local/caller view only; sender has no initialization. */
typedef struct NativeNetworkReceiveFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    uint32_t sender;
    void *return_address;
    int32_t *out_slot;
    void *data;
    uint32_t *size;
    int32_t receive_all;
} NativeNetworkReceiveFrame;
typedef char Network_ReceiveFrame40[(sizeof(NativeNetworkReceiveFrame)==40)?1:-1];
typedef char Network_ReceiveSender16[(offsetof(NativeNetworkReceiveFrame,sender)==16)?1:-1];
typedef char Network_ReceiveReturn20[(offsetof(NativeNetworkReceiveFrame,return_address)==20)?1:-1];
typedef char Network_ReceiveArguments[(offsetof(NativeNetworkReceiveFrame,out_slot)==24 && offsetof(NativeNetworkReceiveFrame,data)==28 && offsetof(NativeNetworkReceiveFrame,size)==32 && offsetof(NativeNetworkReceiveFrame,receive_all)==36)?1:-1];

/* @original Network_Send (IGN_WIN.EXE @ 0x0045A140, original source unknown)
 * @fidelity EXACT
 */
/* Keep the shared invalid-slot exit and direct call through the ordinary
 * session cell. See windows_network_send_c_recovery.md for full-owner evidence. */
int32_t Network_Send(int32_t player_slot, void *data, uint32_t size)
{
    uint32_t target;
    int32_t result;
    if (player_slot == 0x01000000) {
        target = 0;
    } else {
        if (player_slot < 0 || player_slot >= (int32_t)(sizeof(g_networkPlayerIds) / sizeof(g_networkPlayerIds[0]))) goto invalid_slot;
        if (g_networkPlayerActive[player_slot] != 1) goto invalid_slot;
        target = g_networkPlayerIds[player_slot];
    }
    result = g_networkSession->vtable->send(g_networkSession,
        g_networkLocalState.local_player, target, 8, data, size);
    if (result == (int32_t)0x8877010EU) return 0xBE0;
    if (result == (int32_t)0x887700E6U) return 0xBEA;
    if (result == (int32_t)0x88770082U) return 0xBEB;
    if (result == (int32_t)0x80070057U) return 0xBEC;
    if (result == (int32_t)0x88770096U) return 0xBED;
    return result == 0 ? 1 : 0xBF4;
invalid_slot:
    return 0xBD6;
}

/* @original Network_Receive (IGN_WIN.EXE @ 0x0045A1F0, original source unknown)
 * @fidelity EXACT
 */
/* Preserve native frame/load/fault order and unwritten all-sender scratch;
 * see windows_network_receive_matching.md. */
int32_t Network_Receive(int32_t *inout_slot, void *data, uint32_t *inout_size, int32_t receive_all)
{
    uint32_t flags;
    uint32_t sender_id;
    int32_t slot;
    int32_t status;
    int32_t result;
    if (receive_all == 1) {
        flags = 1u;
    } else {
        flags = 2u;
        slot = *inout_slot;
        if (slot < 0 || slot >= 23 || g_networkPlayerActive[slot] != 1) {
            return 0xBD7;
        }
        sender_id = g_networkPlayerIds[slot];
    }
    do {
        status = g_networkSession->vtable->receive(
            g_networkSession,
            &sender_id,
            (uint32_t *)&g_networkLocalPlayer,
            flags,
            data,
            inout_size);
        if (sender_id != 0u) {
            result = Network_ResolveSenderSlot(inout_slot, data, inout_size, status, sender_id);
            g_fileErrorLine = result;
            return result;
        }
        result = Network_HandleSystemMessage((const uint32_t *)data, inout_size, status);
        g_fileErrorLine = result;
    } while (result == 1);
    return result;
}

/* @original Network_HandleSystemMessage (IGN_WIN.EXE @ 0x0045A2B0, original source unknown)
 * @fidelity EXACT
 */
int32_t Network_HandleSystemMessage(const uint32_t *data, uint32_t *size, int32_t status)
{
    (void)size;
    if (status == (int32_t)0x8877001Eu) {
        return 0xC44;
    }
    if (status == (int32_t)0x80070057u) {
        return 0xC4E;
    }
    if (status != 0) {
        return 0xC58;
    }
    switch (*data) {
    case 0x31u: g_networkSessionActive = 0; return 0xC8A;
    case 0x101u: g_networkSessionActive = 0; return 0xC80;
    default: return 1;
    }
}

/* @original Network_ResolveSenderSlot (IGN_WIN.EXE @ 0x0045A310, original source unknown)
 * @fidelity EXACT
 */
int32_t Network_ResolveSenderSlot(
    int32_t *out_slot,
    void *data,
    uint32_t *size,
    int32_t status,
    uint32_t sender_id)
{
    uint32_t byte_offset;
    int32_t index;
    (void)data;
    (void)size;
    if (status == (int32_t)0x8877001Eu) {
        return 0xC08;
    }
    if (status == (int32_t)0x80070057u) {
        return 0xC12;
    }
    if (status == (int32_t)0x88770096u) {
        return 0xC1C;
    }
    if (status == (int32_t)0x887700BEu) {
        return 0xC26;
    }
    if (status != 0) {
        return 0xC30;
    }
    index = 0;
    if (g_networkPlayerCount > 0) {
        byte_offset = 0;
        do {
            if (*(const volatile uint32_t *)((const volatile uint8_t *)g_networkPlayerIds +
                    byte_offset) == sender_id &&
                *(const volatile int32_t *)((const volatile uint8_t *)g_networkPlayerActive +
                    byte_offset) == 1) {
                break;
            }
            byte_offset += sizeof(g_networkPlayerIds[0]);
            index++;
        } while (index < g_networkPlayerCount);
    }
    /* The original checks the active cell even after exhausting the search. */
    if (g_networkPlayerActive[index] == 0) {
        return 0xC1C;
    }
    if (index < g_networkPlayerCount) {
        *out_slot = index;
        return 1;
    }
    return 0xC31;
}
