// nifm:u / nifm:s / nifm:a - network interface manager. Behaves like a console with networking turned off: every
// connection request is answered at once with "network communication disabled", so a game's online parts (Super
// Mario Odyssey's news, Balloon World, ...) take their own offline path. Without this, the logging stub returned no
// IGeneralService / IRequest object and nn::nifm::detail::RequestClient's constructor used a null session (crash).
// Command ids follow the public IStaticService / IGeneralService / IRequest interfaces.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "../hle.h"
#include "../ipc.h"
#include "../kernel.h"

// Result (module 110): network communication disabled (what a game sees in airplane mode)
#define NIFM_RESULT(desc) (110u | ((uint32_t)(desc) << 9))
#define RESULT_NETWORK_DISABLED NIFM_RESULT(1111)

enum { REQ_STATE_INVALID = 1, REQ_STATE_ON_HOLD = 2, REQ_STATE_ACCEPTED = 3, REQ_STATE_BLOCKING = 4 };

typedef struct {
    KEvent *ev[2];
    uint32_t readable[2];
    int submitted;
} NifmRequest;

static void signal_both(NifmRequest *r) {
    pthread_mutex_lock(&g_klock);
    for (int i = 0; i < 2; i++)
        if (r->ev[i]) kernel_signal((KObject *)r->ev[i]);
    pthread_mutex_unlock(&g_klock);
}

static void nifm_request(Service *s, IpcReq *req, IpcResp *resp) {
    NifmRequest *r = s->state;
    switch (req->cmd) {
    case 0:  // GetRequestState
        OUT(uint32_t, 0) = REQ_STATE_INVALID;
        resp_size(resp, 4);
        return;
    case 1:  // GetResult
        resp->result = r->submitted ? RESULT_NETWORK_DISABLED : 0;
        return;
    case 2:  // GetSystemEventReadableHandles
        resp->copy_handles[resp->ncopy++] = r->readable[0];
        resp->copy_handles[resp->ncopy++] = r->readable[1];
        return;
    case 3:  // Cancel
        r->submitted = 0;
        signal_both(r);
        return;
    case 4:  // Submit: refused at once
        r->submitted = 1;
        signal_both(r);
        LOG("[nifm] request submitted: refused (networking off)\n");
        return;
    case 5:   // SetRequirement
    case 6:   // SetRequirementPreset
    case 8:   // SetPriority
    case 9:   // SetNetworkProfileId
    case 10:  // SetRejectable
    case 11:  // SetConnectionConfirmationOption
    case 12:  // SetPersistent
    case 13:  // SetInstant
    case 14:  // SetSustainable
    case 15:  // SetRawPriority
    case 16:  // SetGreedy
    case 17:  // SetSharable
    case 18:  // SetRequirementByRevision
    case 23:  // SetKeptInSleep
    case 24:  // RegisterSocketDescriptor
    case 25:  // UnregisterSocketDescriptor
        return;
    case 21:  // GetAppletInfo: no applet to show
        OUT(uint32_t, 0) = 0;
        OUT(uint32_t, 4) = 0;
        OUT(uint32_t, 8) = 0;
        resp_size(resp, 12);
        return;
    default:
        LOG("[nifm] IRequest cmd %u (ok)\n", req->cmd);
        resp_size(resp, 0x10);
    }
}

static Service *new_request(void) {
    NifmRequest *r = calloc(1, sizeof *r);
    uint32_t w;
    for (int i = 0; i < 2; i++) r->ev[i] = kernel_create_event_pair(&w, &r->readable[i]);
    return service_new("nifm:IRequest", nifm_request, r);
}

static void nifm_general(Service *s, IpcReq *req, IpcResp *resp) {
    (void)s;
    switch (req->cmd) {
    case 1: {  // GetClientId -> a client id in the output buffer
        IpcBuf *b = out_buf(req, 0);
        if (b && b->addr && b->size >= 4) *(uint32_t *)(uintptr_t)b->addr = 1;
        return;
    }
    case 4:  // CreateRequest(requirement preset)
        ipc_return_object(resp, new_request());
        return;
    case 5:   // GetCurrentNetworkProfile
    case 12:  // GetCurrentIpAddress
    case 15:  // GetCurrentIpConfigInfo
    case 18:  // GetInternetConnectionStatus
        resp->result = RESULT_NETWORK_DISABLED;
        return;
    case 16:  // SetWirelessCommunicationEnabled
        return;
    case 17:  // IsWirelessCommunicationEnabled
    case 20:  // IsEthernetCommunicationEnabled
    case 21:  // IsAnyInternetRequestAccepted
    case 22:  // IsAnyForegroundRequestAccepted
        OUT(uint8_t, 0) = 0;
        resp_size(resp, 1);
        return;
    default:
        LOG("[nifm] IGeneralService cmd %u (ok)\n", req->cmd);
        resp_size(resp, 0x10);
    }
}

static void nifm_static(Service *s, IpcReq *req, IpcResp *resp) {
    if (req->cmd == 4 || req->cmd == 5) {  // CreateGeneralServiceOld / CreateGeneralService
        ipc_return_object(resp, service_new("nifm:IGeneralService", nifm_general, NULL));
        return;
    }
    LOG("[nifm] %s cmd %u (ok)\n", s->name, req->cmd);
}

SERVICE("nifm:u", nifm_u) { nifm_static(s, req, resp); }
SERVICE("nifm:s", nifm_s) { nifm_static(s, req, resp); }
SERVICE("nifm:a", nifm_a) { nifm_static(s, req, resp); }
