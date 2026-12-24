#ifndef PID_INCREMENTAL_H
#define PID_INCREMENTAL_H

typedef struct {
    float kp;
    float ki_per_sample;
    float kd_per_sample;
    float output_min;
    float output_max;
    float previous_error;
    float previous_previous_error;
    float output;
} pid_incremental_t;

void pid_incremental_init(pid_incremental_t *pid, float kp, float ki_per_sample,
                          float kd_per_sample, float output_min, float output_max,
                          float initial_output);
float pid_incremental_update(pid_incremental_t *pid, float setpoint, float measurement);

#endif
