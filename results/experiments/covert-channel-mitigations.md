# Covert-channel mitigation attempts, 2026-12-15 (QEMU x86_64). Pass/fail lines only.

## A. slm launch="session" for infotainment, NO policy (naive image)
IVI| infotainment started pid=4109 uid=0
slm: Component 'ivi' (pid 4109) terminated by uncaught signal 9
IVI| infotainment started pid=1060879 uid=0
ADV v_sigqueue_ivi     DENIED   sigqueue(1060879): Operation not permitted
ADV i_sem_open         SHARED   opened vision's semaphore /cl-adv-sem: a covert channel
ADV i_signal_slm       TAMPERED may signal slm (pid 4105): could stop all restarts
slm: Component 'ivi' (pid 1060879) terminated by uncaught signal 9
IVI| infotainment started pid=1851405 uid=0

## B. same, secure policy + ivi_t {session, channel_connect:console_t}
slm: Error while starting component 'ivi': Operation not permitted
TEST ivi_restarted_by_slm FAIL
ADV v_sigqueue_ivi     NONE     no infotainment pid given
ADV i_sem_open         SHARED   opened vision's semaphore /dev/dms/cl-adv-sem: a covert channel
ADV i_signal_slm       TAMPERED may signal slm (pid 36873): could stop all restarts

## Earlier the same day (secure log, before revert):
- setsid() inside jailed processes: EPERM ("adv: setsid: Operation not permitted")
- launcher spawning infotainment with POSIX_SPAWN_SETSID, ivi_t with session / session:1-2147483647: EPERM
- launcher fork + setsid() in the child, same abilities: EPERM
- slm launch="session" + session ability, without console_t: "slm: Error while starting component 'ivi': Operation not permitted"

## C. named semaphores: secpolcompile probes (no rule form exists)
- allow t self:ability { pathspace:sem }  -> ability 'pathspace' does not support sub-ranges
- allow t self:ability { path_trust:sem } -> ability 'path_trust' does not support sub-ranges
- allow t self:ability { mem_global:sem } -> ability 'mem_global' does not support sub-ranges
- allow t self:sem create                -> undefined class 'sem'
- allow_link t sem / allow_attach t sem   -> non-absolute path 'sem'
- procmgr.h lists no ability for named semaphores (MSG_QUEUE exists for message queues)
- ADV semprobe (every run): a mode-0 root semaphore named /dev/dms does not block /dev/dms/probe; /dev/sem is flat
