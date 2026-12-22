// The C library declares these only with _GNU_SOURCE, which Bober does not define.
#pragma once

#define MFD_CLOEXEC 1U
int memfd_create(const char *name, unsigned flags);
