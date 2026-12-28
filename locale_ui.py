"""Extra static and dynamic layers. Values stay in C, labels stay here."""
# Loaded by ui.py once per language. A leading space in the diagnostic trace
# is a column delimiter. Preserve numbers and technical units exactly.
phrases=[
 ('Package PL lock','封装功耗锁','パッケージ電力ロック'),
 ('Enable','启用','有効'),('Clamp','钳位','クランプ'),('Tau','时间窗','時定数'),
 ('Tj target','结温目标','目標接合温度'),('TCC offset','TCC 偏移','TCC オフセット'),
 ('TCC target','TCC 目标','TCC 目標'),('PL1 override','PL1 覆盖','PL1 上書き'),
 ('PL2 override','PL2 覆盖','PL2 上書き'),('field','设定值','設定値'),
 ('time','时间','時間'),('Auto','自动','自動'),('(0 = default policy)','(0 = 默认策略)','(0 = 既定値)'),
 ('TDC limit','TDC 上限','TDC 上限'),('window','时间窗','時間枠'),
 ('ACPI passive trip','ACPI 被动散热阈值','ACPI パッシブ冷却しきい値'),
 ('saved field','保存值','保存値'),('disabled','已禁用','無効'),
 ('IA Loadline','IA 负载线','IA ロードライン'),('AC raw','AC 原始值','AC 生値'),
 ('DC raw','DC 原始值','DC 生値'),('(0 = auto)','(0 = 自动)','(0 = 自動)'),
 ('ON','开','オン'),('OFF','关','オフ'),('N/A','不适用','該当なし'),
]
locks=[
 ('OC Lock','超频锁','OC ロック'),('CFG Lock','CFG 锁','CFG ロック'),
 ('OC Feature','超频功能','OC 機能'),('XTU Interface','XTU 接口','XTU インターフェイス'),
 ('Package PL MSR Lock','封装功耗寄存器锁','パッケージ電力 MSR ロック'),
 ('cTDP Lock','可调 TDP 锁','可変 TDP ロック'),('PL3 Override','PL3 覆盖','PL3 上書き'),
 ('PL3 Lock','PL3 锁','PL3 ロック'),('PL4 Lock','PL4 锁','PL4 ロック'),
 ('IA TDC Lock','IA TDC 锁','IA TDC ロック'),('TCC Offset Lock','TCC 偏移锁','TCC オフセットロック'),
 ('PROCHOT Lock','PROCHOT 锁','PROCHOT ロック'),('CPU Run Control Lock','CPU 运行控制锁','CPU 実行制御ロック'),
 ('DDR Thermal Lock','DDR 温控锁','DDR 温度制御ロック'),('USB Overcurrent Lock','USB 过流保护锁','USB 過電流保護ロック'),
 ('RTC Memory Lock','RTC 存储锁','RTC メモリロック'),('BIOS Lock','BIOS 锁','BIOS ロック'),
 ('Core VR DC Override','核心 VR 直流覆盖','コア VR DC 上書き')]
import re
assert [k[0] for k in locks]==re.findall(r'\{0x[0-9a-f]+,L"([^"]+)"',(D/'src/saved.h').read_text())
for j,words in enumerate(phrases):
 s=tr(*words)
 new(round(ft(face,24).getlength(s))+4,46,'#111112')
 t(2,22,s,24,bright,face)
 put('term'+str(j))
for j,words in enumerate(locks):
 new(545,46,'#111112')
 label(0,22,tr(*words),25,limit=530)
 put('field'+str(j),174+800*(j%2),371+54*(j//2))
new(194,46,'#111112')
label(0,22,tr('MiB   Part.','MiB   分区','MiB   区画'),25,limit=190)
put('part',905,0)
new(1920,1080)
t(960,529,tr('Restarting into BIOS Setup. Saved profile unchanged.','即将重启进入 BIOS 设置，已保存档位保持不变。','再起動して BIOS 設定を開きます。保存した設定は変更されません。'),35,bright,face,'mm')
put('setup')
# Compact text view when the console cannot supply CJK glyphs.
new(1920,1080)
langhead()
label(140,103,tr('Text view','文本视图','テキスト表示')+'    /    GX502GW    /    BIOS 308',29)
rule(136,174,1648)
label(140,272,tr('Core and cache offsets','核心与缓存电压偏移','コアとキャッシュのオフセット'),31,bold=True)
for j,v in enumerate(vals):
 label(200,362+85*j,'[ '+str(j)+' ]',29)
 label(340,362+85*j,v+' mV',31,amber if j==3 else bright)
 label(645,362+85*j,tr(['Stock','Light','Daily','Deep · Higher risk'],['原压','轻度降压','日常降压','深度降压 · 高风险'],['定格','軽め','常用','最大・高リスク'])[j],28)
label(140,741,tr('↑ ↓   Select     Enter   Save & boot     0 / Esc   Select stock     T   Graphics','↑ ↓   选择档位     Enter   保存并启动     0 / Esc   选择原压     T   图形界面','↑ ↓   選択     Enter   保存して起動     0 / Esc   定格を選択     T   グラフィック'),27,limit=1600)
label(140,808,tr('Countdown paused. Select 0 and press Enter to recover.','倒计时已暂停。上次启动失败时请按 0，再按回车恢复原压。','カウントダウン停止中。前回の起動に失敗した場合は 0 と Enter で定格に戻します。'),26,dim,limit=1600)
rule(136,946,1648)
footer(list(zip(['I','P','V','F','Q','F8','F12'],tr(['Locks','Limits','Verify','Aspect','Exit','Boot device','BIOS'],['锁项','功耗限制','引导校验','比例','退出菜单','启动设备','进 BIOS'],['ロック','電力制限','検証','比率','終了','起動デバイス','BIOS']))))
put('compact')
new(240,54)
label(0,26,tr('Saved','已保存','保存済み'),25,blue)
put('mark')
