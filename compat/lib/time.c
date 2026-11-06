#include <sys/select.h>
#include <sys/time.h>
#include <sys/times.h>
#include <time.h>

#define NANOSECONDS_PER_MICROSECOND 1000L
#define DAYS_IN_400_YEARS 146097L
#define YEARS_IN_ERA 400L
#define DAYS_TO_EPOCH 719468L

extern int times(struct tms *);

clock_t clock(void) {
  struct tms usage;
  if (times(&usage) < 0) return -1;
  return usage.tms_utime + usage.tms_stime;
}

int clock_gettime(clockid_t clock_id, struct timespec *result) {
  struct timeval now;
  (void)clock_id;
  if (gettimeofday(&now, NULL) < 0) return -1;
  result->tv_sec = now.tv_sec;
  result->tv_nsec = now.tv_usec * NANOSECONDS_PER_MICROSECOND;
  return 0;
}

int nanosleep(const struct timespec *request, struct timespec *remaining) {
  struct timeval timeout;
  timeout.tv_sec = request->tv_sec;
  timeout.tv_usec = request->tv_nsec / NANOSECONDS_PER_MICROSECOND;
  if (remaining != NULL) {
    remaining->tv_sec = 0;
    remaining->tv_nsec = 0;
  }
  return select(0, NULL, NULL, NULL, &timeout);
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

time_t mktime(struct tm *when) {
  long year = when->tm_year + 1900L + when->tm_mon / 12;
  int month = when->tm_mon % 12;
  if (month < 0) {
    month += 12;
    year--;
  }
  const long days = days_from_civil(year, month + 1, 1) + when->tm_mday - 1;
  time_t result = days * 86400L + when->tm_hour * 3600L +
                  when->tm_min * 60L + when->tm_sec;
  const struct tm *local = localtime(&result);
  result -= local->tm_gmtoff;
  *when = *localtime(&result);
  return result;
}
