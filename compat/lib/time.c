#include <errno.h>
#include <limits.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/times.h>
#include <time.h>

#define NANOSECONDS_PER_MICROSECOND 1000L
#define NANOSECONDS_PER_SECOND 1000000000L
#define MICROSECONDS_PER_SECOND 1000000L
#define SECONDS_PER_MINUTE 60L
#define SECONDS_PER_HOUR 3600L
#define SECONDS_PER_DAY 86400L
#define SECONDS_PER_SEASON (91L * SECONDS_PER_DAY)
#define SECONDS_PER_HALF_YEAR (183L * SECONDS_PER_DAY)
#define DAYS_IN_400_YEARS 146097L
#define YEARS_IN_ERA 400L
#define DAYS_TO_EPOCH 719468L


clock_t clock(void) {
  struct tms usage;
  if (times(&usage) < 0) return -1;
  return usage.tms_utime + usage.tms_stime;
}

int clock_gettime(clockid_t clock_id, struct timespec *result) {
  struct timeval now;
  /* The system has no monotonic clock, so CLOCK_MONOTONIC reads the time of day. */
  if (clock_id != CLOCK_REALTIME && clock_id != CLOCK_MONOTONIC) {
    errno = EINVAL;
    return -1;
  }
  if (gettimeofday(&now, NULL) < 0) return -1;
  result->tv_sec = now.tv_sec;
  result->tv_nsec = now.tv_usec * NANOSECONDS_PER_MICROSECOND;
  return 0;
}

int nanosleep(const struct timespec *request, struct timespec *remaining) {
  struct timeval timeout;
  struct timeval start;
  struct timeval end;
  if (request->tv_sec < 0 || request->tv_nsec < 0 ||
      request->tv_nsec >= NANOSECONDS_PER_SECOND) {
    errno = EINVAL;
    return -1;
  }
  /* Round up, so that the sleep is at least as long as the request. */
  timeout.tv_sec = request->tv_sec;
  timeout.tv_usec = (request->tv_nsec + NANOSECONDS_PER_MICROSECOND - 1) /
                    NANOSECONDS_PER_MICROSECOND;
  if (timeout.tv_usec == MICROSECONDS_PER_SECOND) {
    timeout.tv_sec++;
    timeout.tv_usec = 0;
  }
  if (gettimeofday(&start, NULL) < 0) return -1;
  if (select(0, NULL, NULL, NULL, &timeout) == 0) {
    if (remaining != NULL) {
      remaining->tv_sec = 0;
      remaining->tv_nsec = 0;
    }
    return 0;
  }
  const int error = errno;
  if (remaining != NULL && error == EINTR && gettimeofday(&end, NULL) == 0) {
    /* The request less the time slept, or zero. */
    long long left =
        (request->tv_sec - (end.tv_sec - start.tv_sec)) * NANOSECONDS_PER_SECOND +
        request->tv_nsec -
        (end.tv_usec - start.tv_usec) * (long long)NANOSECONDS_PER_MICROSECOND;
    if (left < 0) left = 0;
    remaining->tv_sec = left / NANOSECONDS_PER_SECOND;
    remaining->tv_nsec = left % NANOSECONDS_PER_SECOND;
  }
  errno = error;
  return -1;
}

/* Days from 1970-01-01 to a date in the proleptic Gregorian calendar, with month
   from 1, using a year that starts in March. */
static long days_from_civil(long year, int month, int day) {
  if (month <= 2) year--;
  const long era = (year >= 0 ? year : year - (YEARS_IN_ERA - 1)) / YEARS_IN_ERA;
  const long year_of_era = year - era * YEARS_IN_ERA;
  const int shifted_month = month > 2 ? month - 3 : month + 9;
  const long day_of_year = (153L * shifted_month + 2) / 5 + day - 1;
  const long day_of_era =
      year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
  return era * DAYS_IN_400_YEARS + day_of_era - DAYS_TO_EPOCH;
}

/* Store seconds in result if time_t can hold them. */
static int fits(long long seconds, time_t *result) {
  if (seconds < LONG_MIN || seconds > LONG_MAX) return 0;
  *result = seconds;
  return 1;
}

/* The offset from UTC at time, and whether it is daylight saving time. */
static long offset_at(time_t time, int *daylight) {
  const struct tm *local = localtime(&time);
  *daylight = local->tm_isdst > 0;
  return local->tm_gmtoff;
}

/* Distances from a time to look for the other offset: across a transition the
   same day, or a season or half a year away. */
static const long probes[] = {-SECONDS_PER_DAY,       SECONDS_PER_DAY,
                              -SECONDS_PER_SEASON,    SECONDS_PER_SEASON,
                              -SECONDS_PER_HALF_YEAR, SECONDS_PER_HALF_YEAR};
/* The probes that cross a transition the same day. */
#define SAME_DAY_PROBES 2

/* Find in offset the offset, other than daylight, nearest time among the first
   count probes. Return whether there is one. */
static int other_offset(time_t time, int daylight, size_t count, long *offset) {
  for (size_t i = 0; i < count; i++) {
    time_t probe;
    int probe_daylight;
    if (!fits((long long)time + probes[i], &probe)) continue;
    *offset = offset_at(probe, &probe_daylight);
    if (probe_daylight != daylight) return 1;
  }
  return 0;
}

time_t mktime(struct tm *when) {
  long year = when->tm_year + 1900L + when->tm_mon / 12;
  int month = when->tm_mon % 12;
  if (month < 0) {
    month += 12;
    year--;
  }
  /* The local time read as UTC, wide so that large fields cannot wrap. */
  const long long local =
      (long long)(days_from_civil(year, month + 1, 1) + when->tm_mday - 1) *
          SECONDS_PER_DAY +
      when->tm_hour * (long long)SECONDS_PER_HOUR +
      when->tm_min * (long long)SECONDS_PER_MINUTE + when->tm_sec;
  time_t result;
  time_t other;
  long offset;
  int daylight;
  int other_daylight;
  if (!fits(local, &result)) goto overflow;
  /* The offset at the guess may not be the offset at the result, near a
     transition, so take the offset at the result until it holds. */
  time_t previous;
  for (int pass = 0; pass < 3; pass++) {
    previous = result;
    if (!fits(local - offset_at(previous, &daylight), &result)) goto overflow;
    if (result == previous) break;
  }
  if (result != previous) {
    /* The results alternate, so local is in a gap that the clock skips. Use the
       offset before the gap, which is the offset at the earlier result. */
    if (!fits(local - offset_at(result < previous ? result : previous, &daylight),
              &result))
      goto overflow;
  }
  if (when->tm_isdst >= 0) {
    /* As asked, even if local does not occur with that offset. */
    if (daylight != (when->tm_isdst > 0) &&
        other_offset(result, daylight, sizeof probes / sizeof probes[0], &offset) &&
        !fits(local - offset, &result))
      goto overflow;
  } else if (other_offset(result, daylight, SAME_DAY_PROBES, &offset) &&
             fits(local - offset, &other) &&
             offset_at(other, &other_daylight) == offset && other < result) {
    /* local occurs twice, as the clock goes back: take the earlier. */
    result = other;
  }
  *when = *localtime(&result);
  return result;
overflow:
  errno = EOVERFLOW;
  return -1;
}
