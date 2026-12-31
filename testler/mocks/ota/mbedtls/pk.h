#pragma once
#include <stddef.h>
#define MBEDTLS_PK_ECDSA 1
struct mbedtls_pk_context{};
inline void mbedtls_pk_init(mbedtls_pk_context*){}
inline void mbedtls_pk_free(mbedtls_pk_context*){}
inline int mbedtls_pk_parse_public_key(mbedtls_pk_context*,const unsigned char*,size_t){return 0;}
inline bool mbedtls_pk_can_do(mbedtls_pk_context*,int){return true;}
inline int mbedtls_pk_verify(mbedtls_pk_context*,int,const unsigned char*,size_t,const unsigned char*,size_t){return mockSig?0:-1;}
