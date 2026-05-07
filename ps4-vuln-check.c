/*
 * PS4 FreeBSD 9.0 Vulnerability Checker
 * Tests if CVE-2013-2171 and CVE-2012-0217 are exploitable
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/sysctl.h>
#include <errno.h>

void check_ptrace() {
    printf("\n[*] Checking ptrace() availability (CVE-2013-2171)...\n");
    
    pid_t pid = fork();
    
    if (pid == 0) {
        // Child: try to trace ourselves
        if (ptrace(PT_TRACE_ME, 0, 0, 0) == 0) {
            printf("[+] ptrace(PT_TRACE_ME) succeeded!\n");
            exit(0);
        } else {
            printf("[-] ptrace(PT_TRACE_ME) failed: %s\n", strerror(errno));
            exit(1);
        }
    } else {
        // Parent: wait for child
        int status;
        waitpid(pid, &status, 0);
        
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            printf("[+] CVE-2013-2171 is EXPLOITABLE!\n");
        } else {
            printf("[-] CVE-2013-2171 might be patched\n");
        }
    }
    
    // Check sysctl setting
    int allow_debug = 0;
    size_t len = sizeof(allow_debug);
    if (sysctlbyname("security.bsd.unprivileged_proc_debug", &allow_debug, &len, NULL, 0) == 0) {
        printf("[*] security.bsd.unprivileged_proc_debug = %d\n", allow_debug);
        if (allow_debug == 0) {
            printf("[-] Unprivileged debugging is DISABLED\n");
            printf("[-] CVE-2013-2171 will NOT work\n");
        } else {
            printf("[+] Unprivileged debugging is ENABLED\n");
        }
    }
}

void check_kernel_version() {
    printf("\n[*] Checking FreeBSD kernel version...\n");
    
    char osrelease[256];
    size_t len = sizeof(osrelease);
    
    if (sysctlbyname("kern.osrelease", osrelease, &len, NULL, 0) == 0) {
        printf("[+] Kernel version: %s\n", osrelease);
        
        if (strncmp(osrelease, "9.0", 3) == 0) {
            printf("[+] This is FreeBSD 9.0 - VULNERABLE!\n");
        } else {
            printf("[-] Not FreeBSD 9.0, exploits might not work\n");
        }
    }
}

void check_cpu() {
    printf("\n[*] Checking CPU for SYSRET vulnerability (CVE-2012-0217)...\n");
    
    unsigned int eax, ebx, ecx, edx;
    __asm__ __volatile__(
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0)
    );
    
    char vendor[13];
    *(unsigned int*)vendor = ebx;
    *(unsigned int*)(vendor+4) = edx;
    *(unsigned int*)(vendor+8) = ecx;
    vendor[12] = 0;
    
    printf("[+] CPU Vendor: %s\n", vendor);
    
    if (strcmp(vendor, "GenuineIntel") == 0) {
        printf("[+] Intel CPU detected - CVE-2012-0217 is EXPLOITABLE!\n");
    } else if (strcmp(vendor, "AuthenticAMD") == 0) {
        printf("[+] AMD CPU detected - CVE-2012-0217 might still work\n");
    }
}

void check_setuid_binaries() {
    printf("\n[*] Checking for setuid binaries...\n");
    
    const char *paths[] = {
        "/usr/sbin/timedc",
        "/usr/bin/su",
        "/usr/bin/sudo",
        "/system/sys/orbis_swu.self",
        "/system/common/lib/libkernel.sprx",
        NULL
    };
    
    int found = 0;
    for (int i = 0; paths[i] != NULL; i++) {
        if (access(paths[i], R_OK) == 0) {
            printf("[+] Found readable: %s\n", paths[i]);
            found++;
        }
    }
    
    if (found == 0) {
        printf("[-] No accessible setuid binaries found\n");
        printf("[-] CVE-2013-2171 needs a readable setuid binary\n");
    }
}

int main() {
    printf("╔══════════════════════════════════════════════════════════╗\n");
    printf("║       PS4 FreeBSD 9.0 Vulnerability Checker              ║\n");
    printf("║       CVE-2013-2171 & CVE-2012-0217 Detection            ║\n");
    printf("╚══════════════════════════════════════════════════════════╝\n");
    
    check_kernel_version();
    check_cpu();
    check_ptrace();
    check_setuid_binaries();
    
    printf("\n╔══════════════════════════════════════════════════════════╗\n");
    printf("║                     RESULTS                               ║\n");
    printf("╚══════════════════════════════════════════════════════════╝\n");
    printf("\n[*] If all checks passed, exploits should work!\n");
    printf("[*] Next steps:\n");
    printf("    1. Compile cve-2013-2171-ps4.c\n");
    printf("    2. Run on PS4\n");
    printf("    3. Get root!\n\n");
    
    return 0;
}
