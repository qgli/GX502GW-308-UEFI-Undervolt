# Executed once for the current language in ui.py
for section in range(4):
 new(1920,1080);im.paste(layers['scene'][2].crop((0,0,1920,179)));langhead()
 title=tr(['BIOS locks & overrides','Power & thermal limits','Windows loader verified','Windows verification failed'],
          ['BIOS 锁项与覆盖设置','功耗与温度限制','Windows 引导校验通过','Windows 引导校验失败'],
          ['BIOS ロックと設定','電力と温度の制限','Windows の起動ファイルを確認しました','Windows の起動ファイルを検証できません'])[section]
 label(140,247,title,39,amber if section==3 else bright,True,limit=1500)
 msg=tr(['Saved BIOS preferences. Runtime enforcement may differ.','CPU registers before Windows starts. BIOS policy values can change in Windows.','The internal drive, loader path, size and SHA-256 match this build.','The expected internal loader could not be verified. No offset was applied.'],
 ['仅显示 BIOS 保存值，进入系统后实际限制可能不同。','上方为进入 Windows 前的处理器寄存器值，下方为 BIOS 保存值。系统接管后可能变化。','内置磁盘、路径、文件大小和 SHA-256 与本版预期一致。','无法校验预期的内置引导器，本次校验未写入电压。'],
 ['BIOS の保存値です。実際の制限とは異なる場合があります。','上段は起動前の CPU レジスタ、下段は BIOS の設定です。起動後に変わることがあります。','内蔵ドライブ、パス、サイズ、SHA-256 が一致しました。','内蔵ブートローダーを確認できません。検証による電圧の変更はありません。'])[section]
 label(140,315,msg,25,dim,limit=1620)
 if section<2:
  for j in range(10 if not section else 9):
   g.rectangle((140,371+54*j,1779,416+54*j),fill='#111112')
  if not section:label(140,923,tr('Raw values are not ASUS LLC levels. PL3 Lock depends on PL3 Override.','原始值不等同于华硕 LLC 等级。PL3 锁取决于 PL3 覆盖设置。','生値は ASUS LLC のレベルとは異なります。PL3 ロックは PL3 上書き設定に依存します。'),20,dim,limit=1610)
  if section:label(140,898,tr('Auto is a setting, not a measured current limit.','Auto 表示自动，无法由此确定实际电流上限。','Auto は設定値です。実測された電流制限ではありません。'),23,dim,limit=1540)
 else:
  t(140,508,r'\EFI\Microsoft\Boot\bootmgfw.efi',37,blue if section==2 else amber,'m')
 rule(136,946,1648)
 label(140,1005,tr('Press any key to return','按任意键返回','いずれかのキーで戻る'),26,bright)
 put('detail'+str(section))
