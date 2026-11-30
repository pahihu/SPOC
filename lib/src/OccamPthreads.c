/* Included by the top-level generated C unit in Pthreads builds. */
#ifdef USE_NONBLOCKING_SOCKETS
#include <poll.h>
#endif
#if defined(SPOC_PTHREAD_POOL) && !defined(_WIN32)
#include <unistd.h>
#endif

/*
 * The lock covers task state, parent/child counts and channel rendezvous.
 * Generated process code runs without the lock. The scheduler thread only
 * waits for completion or detects a deadlock.
 */
static pthread_mutex_t scheduler_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t scheduler_changed = PTHREAD_COND_INITIALIZER;
#ifndef SPOC_PTHREAD_POOL
static pthread_attr_t worker_attributes;
#endif
static pthread_condattr_t wait_attributes;
static struct timespec timer_origin;
#ifndef SPOC_PTHREAD_POOL
static int scheduler_started;
#endif
static int progress_count; /* Running tasks and tasks waiting for external events. */
static int next_task_id;

static void ThreadCheck(int error, const char *operation)
{
  if (error != 0)
  {
    fprintf(stderr, "SPOC: %s: %s\n", operation, strerror(error));
    exit(1);
  }
}

static void LockScheduler(void)
{
  ThreadCheck(pthread_mutex_lock(&scheduler_lock), "locking scheduler mutex");
}

static void UnlockScheduler(void)
{
  ThreadCheck(pthread_mutex_unlock(&scheduler_lock), "unlocking scheduler mutex");
}

static void SchedulerChanged(void)
{
  ThreadCheck(pthread_cond_signal(&scheduler_changed), "signaling scheduler");
}

static struct timespec MonotonicTime(void)
{
  struct timespec now;
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    ThreadCheck(errno, "reading monotonic clock");
  return now;
}

static uint64_t ElapsedMicros(struct timespec now)
{
  int64_t secs = now.tv_sec - timer_origin.tv_sec;
  int64_t nsecs = now.tv_nsec - timer_origin.tv_nsec;
  return (uint64_t)((secs * INT64_C(1000000000) + nsecs) / 1000);
}

static unsigned TimerTick(void)
{
  return CURTASK->TaskPriority == HighPriority ? 1 : 64;
}

tTimer ReadTimer(void)
{
  return (tTimer)(ElapsedMicros(MonotonicTime()) / TimerTick());
}

/* AFTER is strict. A deadline equal to the current tick waits one more tick. */
static int TimerDeadline(tTimer when, struct timespec *deadline)
{
  struct timespec now = MonotonicTime();
  uint64_t micros = ElapsedMicros(now);
  unsigned tick = TimerTick();
  tTimer remaining = (tTimer)((uintptr_t)when - (uintptr_t)(micros / tick));
  uint64_t ticks;
  uint64_t extra_micros;

  if (remaining < 0)
    return false;

  ticks = (uint64_t)remaining;
  extra_micros = (ticks % 1000000) * tick + tick - micros % tick;
  deadline->tv_sec = now.tv_sec + (ticks / 1000000) * tick + extra_micros / 1000000;
  deadline->tv_nsec = now.tv_nsec + (extra_micros % 1000000) * 1000;
  if (deadline->tv_nsec >= 1000000000)
  {
    deadline->tv_sec++;
    deadline->tv_nsec -= 1000000000;
  }
  return true;
}

static int WaitUntil(pthread_cond_t *condition, const struct timespec *deadline)
{
#if defined(__APPLE__) || defined(_WIN32)
  struct timespec now = MonotonicTime();
  struct timespec remaining = {deadline->tv_sec - now.tv_sec,
                               deadline->tv_nsec - now.tv_nsec};
  if (remaining.tv_nsec < 0)
  {
    remaining.tv_sec--;
    remaining.tv_nsec += 1000000000;
  }
  if (remaining.tv_sec < 0)
    return ETIMEDOUT;
#ifdef _WIN32
  /* Winpthreads has a relative wait with millisecond granularity. */
  remaining.tv_nsec = ((remaining.tv_nsec + 999999) / 1000000) * 1000000;
  if (remaining.tv_nsec == 1000000000)
  {
    remaining.tv_sec++;
    remaining.tv_nsec = 0;
  }
  if (remaining.tv_sec > 86400)
    remaining = (struct timespec){86400, 0};

  int error = pthread_cond_timedwait_relative_np(condition, &scheduler_lock, &remaining);
  if (error == ETIMEDOUT)
  {
    now = MonotonicTime();
    if (now.tv_sec < deadline->tv_sec ||
        (now.tv_sec == deadline->tv_sec && now.tv_nsec < deadline->tv_nsec))
      return 0;
  }
  return error;
#else
  return pthread_cond_timedwait_relative_np(condition, &scheduler_lock, &remaining);
#endif
#else
  return pthread_cond_timedwait(condition, &scheduler_lock, deadline);
#endif
}

static int CanProgress(tTaskMode state)
{
  return state == EXEC_p || state == TWAIT_p || state == TALTING_p ||
         state == TSOCK_p;
}

/* The caller holds scheduler_lock throughout a state transition. */
static void SetTaskState(tTask *task, tTaskMode state)
{
  progress_count += CanProgress(state) - CanProgress(task->state);
  task->state = state;
#ifndef SPOC_PTHREAD_POOL
  SchedulerChanged();
#endif
}

#ifdef SPOC_PTHREAD_POOL
/* Pooled processes yield through the generated C continuation, not a C stack. */
typedef struct SpocWorker
{
  pthread_t thread;
  pthread_cond_t available;
  tTask *head[NUM_PRIORITY_LEVELS];
  tTask *tail[NUM_PRIORITY_LEVELS];
  size_t queued;
  int busy;
  int idle;
} SpocWorker;

static SpocWorker *workers;
static size_t worker_count;
static size_t running_count;
static int shutting_down;
static tTask *timers;
#ifdef USE_NONBLOCKING_SOCKETS
static tTask *sockets;
static struct timespec socket_scan;
#endif
static _Thread_local SpocWorker *current_worker;
static _Thread_local int parked;

static int Before(struct timespec a, struct timespec b)
{
  return a.tv_sec < b.tv_sec || (a.tv_sec == b.tv_sec && a.tv_nsec < b.tv_nsec);
}

static void NotifyIdleWorkers(void)
{
  for (size_t i = 0; i < worker_count; ++i)
    if (workers[i].idle)
      ThreadCheck(pthread_cond_signal(&workers[i].available), "updating worker deadline");
}

static void Enqueue(tTask *task)
{
  SpocWorker *worker = task->worker;
  int priority = task->TaskPriority;

  task->ready_next = NoTask;
  if (worker->tail[priority] == NoTask)
    worker->head[priority] = task;
  else
    worker->tail[priority]->ready_next = task;
  worker->tail[priority] = task;
  worker->queued++;
  if (worker->idle)
    ThreadCheck(pthread_cond_signal(&worker->available), "waking worker");
}

static tTask *Dequeue(SpocWorker *worker)
{
  for (int priority = 0; priority < NUM_PRIORITY_LEVELS; ++priority)
  {
    tTask *task = worker->head[priority];
    if (task != NoTask)
    {
      worker->head[priority] = task->ready_next;
      if (worker->head[priority] == NoTask)
        worker->tail[priority] = NoTask;
      worker->queued--;
      return task;
    }
  }
  return NoTask;
}

static SpocWorker *ChooseWorker(void)
{
  SpocWorker *best = current_worker ? current_worker : &workers[0];

  for (size_t i = 0; i < worker_count; ++i)
    if (workers[i].queued + workers[i].busy < best->queued + best->busy)
      best = &workers[i];
  return best;
}

static void RemoveEvent(tTask **head, tTask *task)
{
  while (*head != task)
    head = &(*head)->event_next;
  *head = task->event_next;
  task->event_next = NoTask;
}
#endif

static void WakeTask(tTask *task)
{
#ifdef CHECK_INTERNALS
  if (task->state == EXEC_p || task->state == STOPPED_p)
    ThreadCheck(EINVAL, "waking a process that is not waiting");
#endif
#ifdef SPOC_PTHREAD_POOL
  if (task->state == TWAIT_p || task->state == TALTING_p)
    RemoveEvent(&timers, task);
#ifdef USE_NONBLOCKING_SOCKETS
  if (task->state == TSOCK_p)
    RemoveEvent(&sockets, task);
#endif
  /* Channel wakeups prefer the communicating worker. Timer and socket
     wakeups keep their worker so one poll does not funnel them all together. */
  if (CURTASK != NoTask)
    task->worker = current_worker;
  SetTaskState(task, EXEC_p);
  /* A peer can wake the task before its generated C call returns. */
  if (!task->running)
    Enqueue(task);
#else
  SetTaskState(task, EXEC_p);
  ThreadCheck(pthread_cond_signal(&task->ready), "waking process");
#endif
}

static void BlockTask(tTaskMode state, const struct timespec *deadline)
{
  tTask *task = CURTASK;
#ifdef CHECK_INTERNALS
  if (task->state != EXEC_p || state == EXEC_p)
    ThreadCheck(EINVAL, "blocking a process that is not running");
#endif
  SetTaskState(task, state);
#ifdef SPOC_PTHREAD_POOL
  parked = true;
  if (deadline)
  {
    tTask **link = &timers;
    task->deadline = *deadline;
    while (*link != NoTask && !Before(*deadline, (*link)->deadline))
      link = &(*link)->event_next;
    task->event_next = *link;
    *link = task;
    if (link == &timers)
      NotifyIdleWorkers();
  }
#else
  while (task->state != EXEC_p)
  {
    int error;
    if (deadline)
      error = WaitUntil(&task->ready, deadline);
    else
      error = pthread_cond_wait(&task->ready, &scheduler_lock);
    if (error == ETIMEDOUT)
    {
      if (task->state != EXEC_p)
        SetTaskState(task, EXEC_p);
      break;
    }
    ThreadCheck(error, "waiting for process");
  }
#endif
}

#ifdef SPOC_PTHREAD_POOL
/* Called with scheduler_lock held. Only idle workers wait in the OS. */
static const struct timespec *PollEvents(void)
{
  const struct timespec *next = NULL;

  if (timers != NoTask
#ifdef USE_NONBLOCKING_SOCKETS
      || sockets != NoTask
#endif
     )
  {
    struct timespec now = MonotonicTime();
    while (timers != NoTask && !Before(now, timers->deadline))
      WakeTask(timers);
    if (timers != NoTask)
      next = &timers->deadline;
#ifdef USE_NONBLOCKING_SOCKETS
    if (sockets != NoTask && !Before(now, socket_scan))
    {
      for (tTask *task = sockets, *following; task != NoTask; task = following)
      {
        struct pollfd descriptor = {task->wait_socket, POLLIN, 0};
        following = task->event_next;
        int result = poll(&descriptor, 1, 0);
        if ((result < 0 && errno != EINTR) || (descriptor.revents & POLLNVAL))
          ThreadCheck(result < 0 ? errno : EBADF, "polling socket");
        if (result > 0)
          WakeTask(task);
      }
      socket_scan = now;
      socket_scan.tv_nsec += 1000000;
      if (socket_scan.tv_nsec >= 1000000000)
      {
        socket_scan.tv_sec++;
        socket_scan.tv_nsec -= 1000000000;
      }
    }
    if (sockets != NoTask && (!next || Before(socket_scan, *next)))
      next = &socket_scan;
#endif
  }
  return next;
}

static void RunReadyTask(tTask *task)
{
  CURTASK = task;
  parked = false;
  if (task->resume_alt)
  {
    task->resume_alt = false;
    task->alt_time = ReadTimer();
  }

  if (setjmp(STOPP_env) != 0)
  {
    LockScheduler();
    BlockTask(STOPPED_p, NULL);
    UnlockScheduler();
    return;
  }
  while (!parked && !task->finished)
  {
#ifdef SHOWTASKING
    fprintf(stderr, "Pthread pool - Task %c%d (%s) IP=%d\n",
            task->TaskPriority == HighPriority ? 'H' : 'L', task->TaskId,
            ((tHeader *)task->FP)->ProcName, ((tHeader *)task->FP)->IP);
#endif
#ifndef NO_DEBUG
    MARK_SCHEDULE();
#endif
    task->Func(task->FP);
  }
}

static void *RunWorker(void *argument)
{
  SpocWorker *worker = argument;
  current_worker = worker;
  LockScheduler();
  while (!shutting_down)
  {
    const struct timespec *next = PollEvents();
    tTask *task = Dequeue(worker);
    if (task == NoTask)
    {
      worker->idle = true;
      if (next)
      {
        /* The task owning the deadline can disappear while this worker sleeps. */
        struct timespec deadline = *next;
        int error = WaitUntil(&worker->available, &deadline);
        if (error != ETIMEDOUT)
          ThreadCheck(error, "waiting for worker deadline");
      }
      else
        ThreadCheck(pthread_cond_wait(&worker->available, &scheduler_lock), "waiting for work");
      worker->idle = false;
      continue;
    }

    worker->busy = true;
    task->running = true;
    ++running_count;
    UnlockScheduler();
    RunReadyTask(task);
    LockScheduler();
    CURTASK = NoTask;
    --running_count;
    worker->busy = false;
    task->running = false;
    if (task->finished)
    {
      tTask *parent = task->Parent;
      --process_count;
      --progress_count;
      if (parent != NoTask && --parent->Children == 0 && parent->state == WAIT_p)
        WakeTask(parent);
    }
    else if (task->state == EXEC_p)
      Enqueue(task);
    if (running_count == 0 && progress_count == 0)
      SchedulerChanged();
  }
  UnlockScheduler();
  return NULL;
}

static size_t WorkerCount(void)
{
#ifdef _WIN32
  SYSTEM_INFO info;
  GetSystemInfo(&info);
  long cores = info.dwNumberOfProcessors;
#else
  long cores = sysconf(_SC_NPROCESSORS_ONLN);
#endif
  const char *setting = getenv("SPOC_WORKERS");

  if (setting)
  {
    char *end;
    errno = 0;
    long count = strtol(setting, &end, 10);
    if (errno || count < 1 || *end != '\0')
      ThreadCheck(EINVAL, "reading SPOC_WORKERS (expected a positive integer)");
    return (size_t)count;
  }
  return cores > 0 ? (size_t)cores : 1;
}
#endif

static void Init_Scheduler(void)
{
#ifdef _WIN32
  InitMultimediaTimer();
#endif
  timer_origin = MonotonicTime();
  ThreadCheck(pthread_condattr_init(&wait_attributes), "initializing condition attributes");
#if !defined(__APPLE__) && !defined(_WIN32)
  ThreadCheck(pthread_condattr_setclock(&wait_attributes, CLOCK_MONOTONIC),
              "selecting monotonic condition clock");
#endif
#ifdef SPOC_PTHREAD_POOL
  worker_count = WorkerCount();
  workers = calloc(worker_count, sizeof(*workers));
  if (!workers)
    ThreadCheck(ENOMEM, "allocating workers");
  for (size_t i = 0; i < worker_count; ++i)
    ThreadCheck(pthread_cond_init(&workers[i].available, &wait_attributes),
                "initializing worker condition");
#else
  ThreadCheck(pthread_attr_init(&worker_attributes), "initializing thread attributes");
  ThreadCheck(pthread_attr_setdetachstate(&worker_attributes, PTHREAD_CREATE_DETACHED),
              "selecting detached worker threads");
#endif
}

static void Scheduler(void)
{
#ifdef SPOC_PTHREAD_POOL
  LockScheduler();
  for (size_t i = 0; i < worker_count; ++i)
    ThreadCheck(pthread_create(&workers[i].thread, NULL, RunWorker, &workers[i]),
                "starting worker");
  while (running_count != 0 || progress_count != 0)
    ThreadCheck(pthread_cond_wait(&scheduler_changed, &scheduler_lock), "waiting for scheduler");
  shutting_down = true;
  for (size_t i = 0; i < worker_count; ++i)
    ThreadCheck(pthread_cond_signal(&workers[i].available), "shutting down worker");
  UnlockScheduler();
  for (size_t i = 0; i < worker_count; ++i)
  {
    ThreadCheck(pthread_join(workers[i].thread, NULL), "joining worker");
    ThreadCheck(pthread_cond_destroy(&workers[i].available), "destroying worker condition");
  }
  ThreadCheck(pthread_condattr_destroy(&wait_attributes), "destroying condition attributes");
  free(workers);
#else
  LockScheduler();
  scheduler_started = true;
  ThreadCheck(pthread_cond_broadcast(&scheduler_changed), "starting root processes");
  while (process_count != 0 && progress_count != 0)
    ThreadCheck(pthread_cond_wait(&scheduler_changed, &scheduler_lock), "waiting for scheduler");
  /*
   * At deadlock every remaining worker is parked. Keep the lock until exit
   * so main can report the stable process count and no frame is reused.
   */
  if (process_count == 0)
  {
    UnlockScheduler();
    ThreadCheck(pthread_attr_destroy(&worker_attributes), "destroying thread attributes");
    ThreadCheck(pthread_condattr_destroy(&wait_attributes), "destroying condition attributes");
  }
#endif
}

#ifndef SPOC_PTHREAD_POOL
static void *RunProcess(void *argument)
{
  tTask *task = argument;
  tTask *parent = task->Parent;
  CURTASK = task;

  if (parent == NoTask)
  {
    LockScheduler();
    while (!scheduler_started)
      ThreadCheck(pthread_cond_wait(&scheduler_changed, &scheduler_lock), "waiting for startup");
    UnlockScheduler();
  }

  if (setjmp(STOPP_env) != 0)
  {
    /* STOP leaves a stopped process for the scheduler to report as deadlocked. */
    LockScheduler();
    BlockTask(STOPPED_p, NULL);
    UnlockScheduler();
    return NULL;
  }
  while (!task->finished)
  {
#ifdef SHOWTASKING
    fprintf(stderr, "Pthreads - Task %c%d (%s) IP=%d\n",
            task->TaskPriority == HighPriority ? 'H' : 'L', task->TaskId,
            ((tHeader *)task->FP)->ProcName, ((tHeader *)task->FP)->IP);
#endif
#ifndef NO_DEBUG
    MARK_SCHEDULE();
#endif
    task->Func(task->FP);
  }

  LockScheduler();
  ThreadCheck(pthread_cond_destroy(&task->ready), "destroying process condition");
  --process_count;
  --progress_count;
  if (parent != NoTask && --parent->Children == 0 && parent->state == WAIT_p)
    WakeTask(parent);
  SchedulerChanged();
  UnlockScheduler();
  /* A parent may reuse both the task and its frame after the unlock. */
  return NULL;
}
#endif

void Start_Process(tTask *task, tFuncPtr function, void *frame, char *name, int priority)
{
#ifndef SPOC_PTHREAD_POOL
  pthread_t worker;
#endif
  tTask *parent = CURTASK;

  if (priority < 0 || priority >= NUM_PRIORITY_LEVELS)
  {
    SETERR(MSG_PRI);
    return;
  }

  task->FP = frame;
  task->Func = function;
  task->state = EXEC_p;
  task->name = name;
  task->Parent = parent;
  task->Children = 0;
  task->finished = false;
  task->AltMode = NotAlting_p;
  task->TaskPriority = parent != NoTask && parent->TaskPriority == HighPriority
                       ? HighPriority : priority;
  ((tHeader *)frame)->ProcName = name;
#ifdef SPOC_PTHREAD_POOL
  task->running = false;
  task->resume_alt = false;
  task->event_next = NoTask;
#else
  ThreadCheck(pthread_cond_init(&task->ready, &wait_attributes), "initializing process condition");
#endif

  LockScheduler();
  task->TaskId = next_task_id++;
  ++process_count;
  ++progress_count;
  if (parent != NoTask)
    ++parent->Children;
#ifdef SPOC_PTHREAD_POOL
  task->worker = ChooseWorker();
  Enqueue(task);
#else
  ThreadCheck(pthread_create(&worker, &worker_attributes, RunProcess, task), "starting occam process");
#endif
  UnlockScheduler();
}

void Start_Placed(tTask *task, tFuncPtr function, void *frame, char *name, int processor)
{
  (void)processor;
  SETERR("PLACED PAR is not supported in this implementation");
  Start_Process(task, function, frame, name, LowPriority);
}

void End_Process(void)
{
  CURTASK->finished = true;
}

void WaitForChildren(void)
{
  LockScheduler();
  if (CURTASK->Children != 0)
    BlockTask(WAIT_p, NULL);
  UnlockScheduler();
}

static void Rendezvous(void *destination, const void *source, long len, long peer_len)
{
  if (len < 0 || len != peer_len)
  {
    fprintf(stderr, "SPOC: channel length mismatch (%ld and %ld)\n", len, peer_len);
    exit(1);
  }
  if (len != 0)
    memcpy(destination, source, (size_t)len);
}

static void ParkOnChannel(CHAN *chan, void *data, long len, tTaskMode state)
{
  chan->Task = CURTASK;
  CURTASK->comms.io.data = data;
  CURTASK->comms.io.len = len;
  BlockTask(state, NULL);
}

static void InvalidChannel(void)
{
  fprintf(stderr, "SPOC: concurrent use of the same channel end\n");
  exit(1);
}

int ChanIn(CHAN *chan, void *data, long len)
{
  LockScheduler();
  tTask *peer = chan->Task;
  if (peer != NoTask)
  {
    if (peer->state != OUT_p)
      InvalidChannel();
    Rendezvous(data, peer->comms.io.data, len, peer->comms.io.len);
    chan->Task = NoTask;
    WakeTask(peer);
  }
  else
    ParkOnChannel(chan, data, len, IN_p);
  UnlockScheduler();
#ifdef SPOC_PTHREAD_POOL
  return parked;
#else
  return 0;
#endif
}

int ChanOut(CHAN *chan, void *data, long len)
{
  LockScheduler();
  tTask *peer = chan->Task;
  if (peer != NoTask && peer->state == IN_p)
  {
    Rendezvous(peer->comms.io.data, data, len, peer->comms.io.len);
    chan->Task = NoTask;
    WakeTask(peer);
  }
  else
  {
    if (peer != NoTask)
    {
      if (peer->AltMode == NotAlting_p || peer->state == OUT_p)
        InvalidChannel();
      if (peer->AltMode == Enabling_p || peer->AltMode == Waiting_p)
        peer->AltMode = Ready_p;
      if (peer->state == ALTING_p || peer->state == TALTING_p)
        WakeTask(peer);
    }
    ParkOnChannel(chan, data, len, OUT_p);
  }
  UnlockScheduler();
#ifdef SPOC_PTHREAD_POOL
  return parked;
#else
  return 0;
#endif
}

void AltStart(void)
{
  LockScheduler();
#ifdef CHECK_INTERNALS
  if (CURTASK->AltMode != NotAlting_p)
    ThreadCheck(EINVAL, "starting an active ALT");
#endif
  CURTASK->AltMode = Enabling_p;
  CURTASK->comms.timer.TimerMode = TimeNotSet_p;
  UnlockScheduler();
}

void EnableChannel(CHAN *chan)
{
  LockScheduler();
  if (chan->Task == NoTask)
    chan->Task = CURTASK;
  else if (chan->Task != CURTASK)
  {
    if (chan->Task->state != OUT_p)
      InvalidChannel();
    CURTASK->AltMode = Ready_p;
  }
  UnlockScheduler();
}

void EnableSkip(void)
{
  LockScheduler();
  CURTASK->AltMode = Ready_p;
  UnlockScheduler();
}

void EnableTimer(tTimer when)
{
  /* Only this worker uses its timer fields during the ALT. */
  tTask *task = CURTASK;
  if (task->comms.timer.TimerMode == TimeNotSet_p || AFTER(task->comms.timer.time, when))
  {
    task->comms.timer.TimerMode = TimeSet_p;
    task->comms.timer.time = when;
  }
}

int AltWait(void)
{
  tTask *task = CURTASK;
  LockScheduler();
  if (task->AltMode == Enabling_p)
  {
    task->AltMode = Waiting_p;
    if (task->comms.timer.TimerMode == TimeSet_p)
    {
      struct timespec deadline;
      if (TimerDeadline(task->comms.timer.time, &deadline))
        BlockTask(TALTING_p, &deadline);
    }
    else
      BlockTask(ALTING_p, NULL);
  }
#ifdef SPOC_PTHREAD_POOL
  if (parked)
    task->resume_alt = true;
  else
#endif
    task->alt_time = ReadTimer();
  UnlockScheduler();
#ifdef SPOC_PTHREAD_POOL
  return parked;
#else
  return 0;
#endif
}

BOOL DisableChannel(int label, CHAN *chan)
{
  BOOL selected = false;
  LockScheduler();
  if (chan->Task == CURTASK)
    chan->Task = NoTask;
  else if (chan->Task != NoTask && CURTASK->AltMode < 0)
  {
    if (chan->Task->state != OUT_p)
      InvalidChannel();
    CURTASK->AltMode = label;
    selected = true;
  }
  UnlockScheduler();
  return selected;
}

BOOL DisableSkip(int label)
{
  BOOL selected;
  LockScheduler();
  selected = CURTASK->AltMode < 0;
  if (selected)
    CURTASK->AltMode = label;
  UnlockScheduler();
  return selected;
}

BOOL DisableTimer(int label, tTimer when)
{
  return AFTER(CURTASK->alt_time, when) && DisableSkip(label);
}

int AltFinish(void)
{
  int label;
  LockScheduler();
  label = CURTASK->AltMode;
  if (label < 0)
    ThreadCheck(EINVAL, "finishing ALT without a selected guard");
  CURTASK->AltMode = NotAlting_p;
  UnlockScheduler();
  return label;
}

void WaitOnTimer(tTimer when)
{
  struct timespec deadline;
  LockScheduler();
  if (TimerDeadline(when, &deadline))
    BlockTask(TWAIT_p, &deadline);
  UnlockScheduler();
}

void WaitSocket(int socket)
{
#ifdef USE_NONBLOCKING_SOCKETS
#ifdef SPOC_PTHREAD_POOL
  if (socket < 0)
    ThreadCheck(EBADF, "waiting for socket");
  LockScheduler();
  CURTASK->wait_socket = socket;
  CURTASK->event_next = sockets;
  sockets = CURTASK;
  socket_scan = MonotonicTime();
  BlockTask(TSOCK_p, NULL);
  NotifyIdleWorkers();
  UnlockScheduler();
#else
  struct pollfd descriptor = {socket, POLLIN, 0};
  int result;

  if (socket < 0)
    ThreadCheck(EBADF, "waiting for socket");
  LockScheduler();
  SetTaskState(CURTASK, TSOCK_p);
  UnlockScheduler();
  do
    result = poll(&descriptor, 1, -1);
  while (result < 0 && errno == EINTR);
  if (result < 0 || (descriptor.revents & POLLNVAL))
    ThreadCheck(result < 0 ? errno : EBADF, "waiting for socket");
  LockScheduler();
  SetTaskState(CURTASK, EXEC_p);
  UnlockScheduler();
#endif
#else
  (void)socket;
  fprintf(stderr, "Error - No SIGSOCKETS\n");
#endif
}

/* poll needs no signal-based socket setup. */
#ifdef USE_NONBLOCKING_SOCKETS
void EnableSocket(int socket) { (void)socket; }
void DisableSocket(int socket) { (void)socket; }
#endif
