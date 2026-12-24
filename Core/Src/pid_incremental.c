#include "pid_incremental.h"

static float clamp(float value, float low, float high) {
    return value < low ? low : (value > high ? high : value);
}

void pid_incremental_init(pid_incremental_t *pid, float kp, float ki_per_sample,
                          float kd_per_sample, float output_min, float output_max,
                          float initial_output) {
    if (pid == 0) return;
    pid->kp = kp; pid->ki_per_sample = ki_per_sample; pid->kd_per_sample = kd_per_sample;
    pid->output_min = output_min; pid->output_max = output_max;
    pid->previous_error = 0.0f; pid->previous_previous_error = 0.0f;
    pid->output = clamp(initial_output, output_min, output_max);
}

float pid_incremental_update(pid_incremental_t *pid, float setpoint, float measurement) {
    if (pid == 0) return 0.0f;
    const float error = setpoint - measurement;
    const float delta = pid->kp * (error - pid->previous_error) +
                        pid->ki_per_sample * error +
                        pid->kd_per_sample * (error - 2.0f * pid->previous_error + pid->previous_previous_error);
    pid->output = clamp(pid->output + delta, pid->output_min, pid->output_max);
    pid->previous_previous_error = pid->previous_error;
    pid->previous_error = error;
    return pid->output;
}
