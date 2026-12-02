import sys
import os
sys.path.insert(0, r"d:\Năm 4\IoT\demo")
os.chdir(r"d:\Năm 4\IoT\demo")
import app

SCENARIOS = [
    ('KB1 - Nuoc dat chuan QCVN 08', {'tram_id':1,'ph':7.25,'do':6.85,'ntu':25.0,'tss':30.0,'temp':28.0,'level':1.50}),
    ('KB2 - O nhiem axit (pH=4.1)',   {'tram_id':1,'ph':4.10,'do':4.20,'ntu':35.0,'tss':42.0,'temp':28.5,'level':1.50}),
    ('KB3 - Mua lu nuoc duc',          {'tram_id':1,'ph':6.80,'do':5.20,'ntu':140.0,'tss':168.0,'temp':27.0,'level':2.85}),
    ('KB4 - Xa thai nhiet 38.5C',    {'tram_id':1,'ph':7.20,'do':4.10,'ntu':30.0,'tss':36.0,'temp':38.5,'level':1.50}),
]

EDGE_CASES = [
    ('Muc nuoc binh thuong (1.50m)', {'tram_id':1,'ph':7.0,'do':6.0,'ntu':25.0,'tss':30.0,'temp':28.0,'level':1.50}),
    ('Muc nuoc LU (2.85m)',          {'tram_id':1,'ph':7.0,'do':6.0,'ntu':25.0,'tss':30.0,'temp':28.0,'level':2.85}),
    ('Muc nuoc CAN KHO (0.30m)',     {'tram_id':1,'ph':7.0,'do':6.0,'ntu':25.0,'tss':30.0,'temp':28.0,'level':0.30}),
    ('Lu + O nhiem tong hop',        {'tram_id':1,'ph':4.5,'do':3.0,'ntu':140.0,'tss':168.0,'temp':28.0,'level':3.60}),
]

def get_led_buzzer(wqi, level):
    if level > 2.5:
        return 'DO NHAP NHAY 2Hz', 'CAP 3 - HU LIEN TUC (Khan cap)'
    elif level < 0.5:
        return 'VANG NHAP NHAY', 'CAP 1 - BIP NHE /30s'
    elif wqi >= 76:
        return 'XANH SANG LIEN TUC', 'TAT HOAN TOAN'
    elif wqi >= 51:
        return 'VANG SANG LIEN TUC', 'CAP 1 - BIP NHE /30s'
    elif wqi >= 26:
        return 'DO SANG LIEN TUC', 'CAP 2 - BIP x2 /5s'
    else:
        return 'DO NHAP NHAY 2Hz', 'CAP 3 - HU LIEN TUC (Khan cap)'

app.init_db()
all_pass = True

print('='*65)
print('  TEST KICH BAN DEMO v2.0 (Nut vat ly ESP32 / Serial Monitor)')
print('='*65)
for name, data in SCENARIOS:
    app.station_states[1] = {'violation_count':0,'safe_count':0,'current_status':'NORMAL','last_violation_reasons':[],'latest_data':None}
    wqi, label = app.calculate_wqi(data, 'Song')
    violations = app.evaluate_thresholds(1, data)
    led, buzzer = get_led_buzzer(wqi, data['level'])
    
    print(f'\n[{name}]')
    print(f'  WQI   : {wqi}/100 -> {label}')
    print(f'  LED   : {led}')
    print(f'  BUZZER: {buzzer}')
    print(f'  LCD   : pH={data["ph"]} | DO={data["do"]}mg/L | NTU={data["ntu"]} | Nhiet={data["temp"]}C | Muc={data["level"]}m')
    if violations:
        print(f'  VI PHAM ({len(violations)} chi tieu):')
        for v in violations:
            print(f'    -> {v["mo_ta"]}')
    else:
        print(f'  VI PHAM: KHONG CO - Dat chuan QCVN 08:2023')

print()
print('='*65)
print('  TEST EDGE CASES - CANH BAO MUC NUOC & TONG HOP')
print('='*65)
for name, data in EDGE_CASES:
    wqi, label = app.calculate_wqi(data, 'Song')
    violations = app.evaluate_thresholds(1, data)
    led, buzzer = get_led_buzzer(wqi, data['level'])
    ok = 'PASS' if (len(violations) > 0 or data['level'] == 1.50) else 'FAIL'
    if 'binh thuong' in name.lower():
        ok = 'PASS' if len(violations) == 0 else 'FAIL'
    if ok == 'FAIL':
        all_pass = False
    print(f'  [{ok}] {name}: WQI={wqi} | Vi_pham={len(violations)} | LED={led}')

print()
# WQI boundary checks
checks = [
    ('Nuoc sach ly tuong', {'ph':7.3,'do':6.8,'tss':25.0,'temp':28.0}, 90, None, 'Song'),
    ('O nhiem hon hop nang', {'ph':4.2,'do':2.5,'tss':160.0,'temp':38.0}, None, 30, 'Song'),
    ('Axit cuc manh pH=1.82', {'ph':1.82,'do':6.6,'tss':0.0,'temp':28.0}, None, 15, 'Song'),
    ('DO cuc thap 1.5mg/L', {'ph':7.0,'do':1.5,'tss':20.0,'temp':28.0}, None, 20, 'Song'),
]
print('='*65)
print('  KIEM TRA NGUONG WQI')
print('='*65)
for name, data, min_val, max_val, loai in checks:
    wqi, label = app.calculate_wqi(data, loai)
    ok = True
    if min_val and wqi < min_val: ok = False
    if max_val and wqi > max_val: ok = False
    if not ok: all_pass = False
    status = 'PASS' if ok else 'FAIL'
    constraint = f'>={min_val}' if min_val else f'<={max_val}'
    print(f'  [{status}] {name}: WQI={wqi} (can {constraint})')

print()
print('='*65)
if all_pass:
    print('  KET QUA: TAT CA TEST PASSED! He thong v2.0 hoat dong chinh xac.')
else:
    print('  KET QUA: CO TEST THAT BAI! Kiem tra lai logic.')
print('='*65)
