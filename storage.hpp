#pragma once

void on_measurement(long long t, double value);
void service(long long now);
void recover();
void cleanup(long long now);