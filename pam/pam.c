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
    if (strlen(pass) != 6){
        return PAM_AUTH_ERR;
    }

    int fds[2];
    if( pipe(fds) == -1){
        return PAM_AUTH_ERR;
    }
    pid_t pid = fork();
    int rc  = 1;
    if (pid == -1) {
        return PAM_AUTH_ERR;
    } else if (pid == 0) {
        close(STDIN_FILENO);
        if(dup2(fds[0], STDIN_FILENO) == -1){
            exit(1);
        }
        close(fds[1]);
        char* args[] = {"/usr/libexec/eta-totp-helper", (char*)user, (char *)NULL};
        execvp(args[0], args);
        exit(1);
    } else {
        close(fds[0]);
        write(fds[1], pass, strlen(pass) + 1);
        close(fds[1]);
        waitpid(pid, &rc, 0);
        if (rc){
            return PAM_AUTH_ERR;
        }
    }
    return PAM_SUCCESS;
}

int pam_sm_setcred(pam_handle_t *pamh, int flags, int argc, const char **argv) {
    (void)pamh; (void)flags; (void)argc, (void)argv;
    return PAM_SUCCESS;
}

