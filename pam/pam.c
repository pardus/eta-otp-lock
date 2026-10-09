#include <pwd.h>

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

#include <security/pam_modules.h>
#include <security/pam_appl.h>
#include <security/pam_ext.h>


int pam_sm_acct_mgmt(pam_handle_t *pamh, int flags, int argc, const char **argv){
    (void)pamh; (void)flags; (void)argc, (void)argv;
    return PAM_SUCCESS;
}

int pam_sm_authenticate(pam_handle_t *pamh, int flags, int argc, const char **argv) {
    (void)pamh; (void)flags; (void)argc, (void)argv;
    const char *user, *pass;

    pam_get_user(pamh,&user,NULL);
    pam_get_authtok(pamh,PAM_AUTHTOK,&pass,NULL);
    //printf("User:%s Pass:%s\n",user,pass);
    pid_t pid = fork();
    int rc  = 1;
    if (pid == -1) {
        puts("Cant fork");
        return PAM_AUTH_ERR;
    } else if (pid == 0) {
        char* args[] = {"/usr/libexec/eta-totp-helper", (char*)user, (char*)pass, (char *)NULL};
        execvp(args[0], args);
        exit(1);
    } else {
        waitpid(pid, &rc, 0);
        if (rc){
            puts("auth fail");
            return PAM_AUTH_ERR;
        }
    }
    return PAM_SUCCESS;
}

int pam_sm_setcred(pam_handle_t *pamh, int flags, int argc, const char **argv) {
    (void)pamh; (void)flags; (void)argc, (void)argv;
    return PAM_SUCCESS;
}

