#ifndef REAPER_PROVIDER_REGISTRATION_TEST_V1_H
#define REAPER_PROVIDER_REGISTRATION_TEST_V1_H
#include "reaper/provider_sdk_v1.h"
#include <string.h>
typedef struct ReaperProviderRegistrationTestStateV1 { uint32_t count; uint32_t invalid; } ReaperProviderRegistrationTestStateV1;
static inline int32_t reaper_provider_registration_capture_v1(void *opaque,const ReaperProviderExportV1 *e) {
 ReaperProviderRegistrationTestStateV1 *s=(ReaperProviderRegistrationTestStateV1 *)opaque;
 if(s==NULL||e==NULL||e->struct_size<(uint32_t)sizeof(*e)||e->contract_suffix==NULL||e->domain==NULL||e->name==NULL||e->abi_major==0U||e->operation==NULL||e->operation->domain==NULL||e->operation->name==NULL||e->operation->abi_major!=e->abi_major||e->operation->abi_minor!=e->abi_minor||e->operation->handler==NULL){if(s!=NULL)s->invalid=1U;return REAPER_PROVIDER_SDK_INVALID_ARGUMENT;}
 if(strlen(e->contract_suffix)>80U||strlen(e->domain)>80U||strlen(e->name)>80U){s->invalid=1U;return REAPER_PROVIDER_SDK_INVALID_ARGUMENT;}
 ++s->count; return REAPER_PROVIDER_SDK_OK;
}
static inline int reaper_provider_registration_test_v1(ReaperProviderRegisterFnV1 fn,uint32_t expected) {
 static const char *consumers[]={"Ivan-VHS/Reaper"};
 ReaperProviderIdentityV1 id={0}; ReaperProviderHostV1 host={0}; ReaperProviderRegistrationTestStateV1 state={0};
 if(fn==NULL||expected==0U)return 0;
 id.struct_size=(uint32_t)sizeof(id); id.abi_version=REAPER_PROVIDER_SDK_ABI_VERSION;
 id.repository="Ivan-VHS/SDKRegistrationTest"; id.source_revision="0123456789abcdef0123456789abcdef01234567";
 id.artifact_sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 id.manifest_sha256="abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789";
 id.maturity=4U; id.consumers=consumers; id.consumer_count=1U;
 host.struct_size=(uint32_t)sizeof(host); host.abi_version=REAPER_PROVIDER_SDK_ABI_VERSION;
 host.identity=&id; host.context=&state; host.register_export=reaper_provider_registration_capture_v1;
 return fn(&host)==REAPER_PROVIDER_SDK_OK&&state.invalid==0U&&state.count==expected;
}
#endif
