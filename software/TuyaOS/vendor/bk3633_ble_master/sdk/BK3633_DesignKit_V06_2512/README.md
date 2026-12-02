<div align='center'>
<font size=10>
BK3633软件发布说明
</font>
</div>

---

## DesignKit发布等级说明:


> A 类：重要问题修复，客户必须修复（修复点做重点说明)。  
> B 类：普通问题修复，客户选择修复。  
> C 类：性能优化，客户可选择修复。  
> D 类：功能增加，客户可选择修复。  
 
| 序号	| 软件版本名称	| 修改内容	| 发布时间	| 发布等级 |
| :---:| :--- | :--- | :--- | :---: 
| 1	| BK3633_DesignKit_V06_2310 | 1、 修改 GCC 编译的一些异常问题。  <br>2、 Gatt 工程增加多绑定功能。<br>3、 增加地址解析功能。 <br>4、 修改 DUT 测试可能不过问题 <br>5、修改 heap 空间可能被异常修改的问题。 |2023/5/30 | C&D |
| 2	| BK3633_DesignKit_V06_2411 | 1、 解决小部分手机 update channel map 引起功耗高的问题。 <br>2、 优化 FCC 测试。<br>3、 同时修改 BOOT 和 APP 部分 flash 驱动，适配 8Mbit flash,使用8Mb FLASH 必须修改。 <br>4、 添加 2M 主从模式。 |2024/1/08 |	D |
| 3 | BK3633_DesignKit_V06_2512 | 1、修改 flash 驱动兼容 GT25Q40 FLASH。<br>2、整合 DUT 测试，灵敏度偏低问题，命令返回异常问题 。<br>3、更新 app_mouse 连接某些电脑,更新链接间隔异常问题 。<br>4、修改 i2c 读取数据可能出现异常的问题 。<br>5、修改扩展广播 buff 大小 。<br>6、优化广播和保持连接的电流，使用 OPTIMIZE_POWER_CONSUMPTION宏控制，适配 app_gatt 工程 。|2024/1/08 |	C&D |