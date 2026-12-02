import sys
import os
sys.path.insert(0, r"d:\Năm 4\IoT\demo")
os.chdir(r"d:\Năm 4\IoT\demo")

content = open('templates/index.html', encoding='utf-8').read()
checks = [
    ('WQI hien thi',         'wqi' in content.lower()),
    ('status hien thi',      'status' in content.lower()),
    ('SSE eventsource',      'eventsource' in content.lower()),
    ('Chart.js bieu do',     'chart' in content.lower()),
    ('Alert/canh bao panel', 'alert' in content.lower()),
    ('Hardware LED panel',   'led' in content.lower()),
    ('Buzzer panel',         'buzzer' in content.lower()),
    ('Mode Auto/Manual',     'mode' in content.lower() or 'manual' in content.lower()),
    ('Scenario kich ban',    'scenario' in content.lower() or 'kich_ban' in content.lower()),
    ('DS18B20 label',        'ds18b20' in content.lower()),
    ('LCD panel',            'lcd' in content.lower()),
]
print('=== KIEM TRA NOI DUNG index.html ===')
missing = []
for name, found in checks:
    tag = 'OK' if found else 'THIEU'
    print(f'  [{tag}] {name}')
    if not found:
        missing.append(name)
print(f'\n  Kich thuoc: {len(content):,} bytes / {content.count(chr(10))} dong')
if missing:
    print(f'\n  CAN BO SUNG: {", ".join(missing)}')
else:
    print('\n  HTML day du, khong can sua!')
