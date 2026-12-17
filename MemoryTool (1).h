#pragma once

#include <dirent.h>
#include <fcntl.h>
#include <iostream>
#include <unistd.h>
#include <sys/uio.h>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <sys/syscall.h>
#include <asm/unistd.h>

#ifndef process_vm_readv
inline ssize_t process_vm_readv(pid_t pid, const struct iovec *local_iov, unsigned long liovcnt,
                                const struct iovec *remote_iov, unsigned long riovcnt,
                                unsigned long flags) {
    return syscall(__NR_process_vm_readv, pid, local_iov, liovcnt, remote_iov, riovcnt, flags);
}
#endif

#ifndef process_vm_writev
inline ssize_t process_vm_writev(pid_t pid, const struct iovec *local_iov, unsigned long liovcnt,
                                 const struct iovec *remote_iov, unsigned long riovcnt,
                                 unsigned long flags) {
    return syscall(__NR_process_vm_writev, pid, local_iov, liovcnt, remote_iov, riovcnt, flags);
}
#endif

class Memory {
public:
    pid_t pid;
    uintptr_t base;

    Memory() : pid(-1), base(0) {}

    bool init(const char *process_name, const char *module_name) {
        pid = get_pid(process_name);
        base = get_module_address(pid, module_name);
        return pid != -1 && base != 0;
    }

    uintptr_t getModule(const char *module_name) {
        return get_module_address(pid, module_name);
    }

    template<typename T>
    T read(uintptr_t address) {
        T value{};
        struct iovec local = {&value, sizeof(T)};
        struct iovec remote = {(void *) address, sizeof(T)};
        process_vm_readv(pid, &local, 1, &remote, 1, 0);
        return value;
    }

    template<typename T>
    bool write(uintptr_t address, T value) {
        struct iovec local = {&value, sizeof(T)};
        struct iovec remote = {(void *) address, sizeof(T)};
        return process_vm_writev(pid, &local, 1, &remote, 1, 0) != -1;
    }

    bool readBuf(uintptr_t address, void *buffer, size_t size) {
        struct iovec local = {buffer, size};
        struct iovec remote = {(void *) address, size};

        ssize_t nread = process_vm_readv(pid, &local, 1, &remote, 1, 0);

        return nread == size;
    }

    bool writeBuf(uintptr_t address, const void *buffer, size_t size) {
        struct iovec local = {(void *) buffer, size};
        struct iovec remote = {(void *) address, size};

        ssize_t nwritten = process_vm_writev(pid, &local, 1, &remote, 1, 0);

        return nwritten == size;
    }

    template<typename T>
    bool read(uintptr_t address, T &value) {
        struct iovec local = {&value, sizeof(T)};
        struct iovec remote = {(void *) address, sizeof(T)};

        return process_vm_readv(pid, &local, 1, &remote, 1, 0) == sizeof(T);
    }

private:
    static pid_t get_pid(const char *process_name) {
        DIR *dir = opendir("/proc");
        if (!dir) return -1;

        struct dirent *entry;
        char path[256], cmdline[256];

        while ((entry = readdir(dir)) != nullptr) {
            if (strspn(entry->d_name, "0123456789") != strlen(entry->d_name)) continue;
            snprintf(path, sizeof(path), "/proc/%s/cmdline", entry->d_name);
            int fd = open(path, O_RDONLY);
            if (fd < 0) continue;
            memset(cmdline, 0, sizeof(cmdline));
            ::read(fd, cmdline, sizeof(cmdline) - 1);
            close(fd);
            if (strncmp(cmdline, process_name, strlen(process_name)) == 0) {
                closedir(dir);
                return atoi(entry->d_name);
            }
        }
        closedir(dir);
        return -1;
    }

    static uintptr_t get_module_address(pid_t process_id, const char *module_name) {
        char filename[256], line[1024];
        snprintf(filename, sizeof(filename), "/proc/%d/maps", process_id);

        FILE *fp = fopen(filename, "r");
        if (!fp) return 0;

        uintptr_t address = 0;
        int count = 0;

        while (fgets(line, sizeof(line), fp)) {
            if (strstr(line, module_name)) {

                uintptr_t start = 0, offset = 0;
                char perms[5] = {0};

                sscanf(line, "%lx-%*lx %4s %lx", &start, perms, &offset);

                if (offset == 0) {
                    count++;

                    if (count == 1) continue;

                    address = start;
                    break;
                }
            }
        }

        fclose(fp);
        return address;
    }
};

inline Memory mem;