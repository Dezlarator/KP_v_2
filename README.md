# Система мониторинга скорости перемешивания

## 📝 Описание проекта
Программа предназначена для мониторинга технологического процесса. Она преобразует измеряемое значение параметра $X$ (скорость перемешивания) в нормированный показатель качества $Q(X)$, проводит оперативный контроль состояния системы и выполняет статистический анализ массива измерений на предмет попадания в заданный допуск.

## ⚙️ Входные данные
- **Параметр $X$**: показатель скорости перемешивания (в условных единицах).
- **Диапазон $X$**: любое вещественное число ($X \in \mathbb{R}$).
- **Формат файла**: одно значение $X$ в строке, дробная часть отделяется точкой. Пустые строки (и строки из одних пробелов) пропускаются, некорректные подсчитываются и выводятся предупреждением в `stderr`.
- **Источник данных**: файл или стандартный ввод `stdin` (имя `-` или пустое имя).
- **Обоснование корректности формулы на всех участках**:
  1. При $X < 140$ используется квадратичная функция, которая определена для всех вещественных чисел.
  2. При $140 \le X \le 180$ вычисляется квадратный корень из выражения $(X - 160 + 20)$, что математически тождественно $(X - 140)$. Поскольку $X \ge 140$, подкоренное выражение всегда $\ge 0$, и корень извлекается корректно.
  3. При $X > 180$ используется линейная функция, не имеющая математических ограничений.

## 📐 Формула преобразования $Q = f(X)$
Расчёт показателя качества производится по следующей кусочно-заданной функции:

$$
Q(X) = \begin{cases} 
\frac{(X - 140)^2}{18} + 8, & \text{при } X < 140 \\
2 \cdot \sqrt{X - 160 + 20} + 42, & \text{при } 140 \le X \le 180 \\
3 \cdot (X - 180) + 60, & \text{при } X > 180 
\end{cases}
$$

## 🧮 Ручной расчёт (Верификация)
Для проверки корректности алгоритма приведены расчёты для трёх контрольных точек:

1. **$X = 100$** (условие $X < 140$):  
   $Q = \frac{(100 - 140)^2}{18} + 8 = \frac{1600}{18} + 8 \approx 88.8889 + 8 = \mathbf{96.8889}$

2. **$X = 165$** (условие $140 \le X \le 180$):  
   $Q = 2 \cdot \sqrt{165 - 140} + 42 = 2 \cdot \sqrt{25} + 42 = 2 \cdot 5 + 42 = \mathbf{52.0000}$

3. **$X = 200$** (условие $X > 180$):  
   $Q = 3 \cdot (200 - 180) + 60 = 3 \cdot 20 + 60 = 60 + 60 = \mathbf{120.0000}$

## 📊 Блок-схемы алгоритма

Блок-схема X → f(X) → Q → CONTROL → STATE   
<img width="2231" height="2702" alt="image" src="https://github.com/user-attachments/assets/407b71cd-4e54-48d8-8a7e-7f26beab85cb" />
[flowchart_quality.drawio](https://github.com/user-attachments/files/36554213/flowchart_quality.drawio)
[Uploading flowch<?xml version='1.0' encoding='utf-8'?>
<mxfile host="app.diagrams.net" modified="2026-12-18T15:00:00.000Z" agent="ChatGPT" version="24.7.17" type="device">
  <diagram id="quality_calculation" name="quality_calculation">
    <mxGraphModel dx="1200" dy="1600" grid="1" gridSize="10" guides="1" tooltips="1" connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="1200" pageHeight="1450" math="0" shadow="0">
      <root>
        <mxCell id="0" />
        <mxCell id="1" parent="0" />
        <mxCell id="start" value="НАЧАЛО" style="ellipse;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="460" y="30" width="180" height="60" as="geometry" />
        </mxCell>
        <mxCell id="input" value="Ввод значения X" style="shape=parallelogram;perimeter=parallelogramPerimeter;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="400" y="140" width="300" height="75" as="geometry" />
        </mxCell>
        <mxCell id="d1" value="X &amp;lt; 140?" style="rhombus;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="440" y="270" width="220" height="115" as="geometry" />
        </mxCell>
        <mxCell id="f1" value="Q = (X − 140)² / 18 + 8" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="45" y="480" width="330" height="80" as="geometry" />
        </mxCell>
        <mxCell id="d2" value="X ≤ 180?" style="rhombus;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="440" y="475" width="220" height="115" as="geometry" />
        </mxCell>
        <mxCell id="f2" value="Q = 2 · √(X − 140) + 42" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="280" y="700" width="360" height="80" as="geometry" />
        </mxCell>
        <mxCell id="f3" value="Q = 3 · (X − 180) + 60" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="700" y="700" width="360" height="80" as="geometry" />
        </mxCell>
        <mxCell id="join" value="Получено значение Q" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="420" y="890" width="260" height="70" as="geometry" />
        </mxCell>
        <mxCell id="control" value="Проверка Q на попадание&lt;br&gt;в допустимый диапазон" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="370" y="1010" width="360" height="90" as="geometry" />
        </mxCell>
        <mxCell id="output" value="Вывод Q и кода состояния" style="shape=parallelogram;perimeter=parallelogramPerimeter;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="330" y="1150" width="440" height="80" as="geometry" />
        </mxCell>
        <mxCell id="end" value="КОНЕЦ" style="ellipse;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="460" y="1280" width="180" height="60" as="geometry" />
        </mxCell>
        <mxCell id="e1" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="start" target="input">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e2" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="input" target="d1">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e3" value="Да" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="d1" target="f1">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e4" value="Нет" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="d1" target="d2">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e5" value="Да" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="d2" target="f2">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e6" value="Нет" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="d2" target="f3">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e7" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="f1" target="join">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e8" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="f2" target="join">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e9" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="f3" target="join">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e10" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="join" target="control">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e11" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="control" target="output">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="e12" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="output" target="end">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
      </root>
    </mxGraphModel>
  </diagram>
</mxfile>art_quality.drawio…]()


Блок-схема Q[] → заданный интервал → STATISTICS   
<img width="2163" height="2343" alt="image" src="https://github.com/user-attachments/assets/5ffd2502-7472-42e3-8902-e5f87b65e97f" />
[flowchart_statistics.drawio](https://github.com/user-attachments/files/36554229/flowchart_statistics.drawio)
[Uploading <?xml version='1.0' encoding='utf-8'?>
<mxfile host="app.diagrams.net" modified="2026-12-18T15:00:00.000Z" agent="ChatGPT" version="24.7.17" type="device">
  <diagram id="statistics_analysis" name="statistics_analysis">
    <mxGraphModel dx="1200" dy="1600" grid="1" gridSize="10" guides="1" tooltips="1" connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="1250" pageHeight="1300" math="0" shadow="0">
      <root>
        <mxCell id="0" />
        <mxCell id="1" parent="0" />
        <mxCell id="start" value="НАЧАЛО" style="ellipse;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="460" y="30" width="180" height="60" as="geometry" />
        </mxCell>
        <mxCell id="input" value="Ввод массива Q[]&lt;br&gt;и границ интервала" style="shape=parallelogram;perimeter=parallelogramPerimeter;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="390" y="130" width="320" height="90" as="geometry" />
        </mxCell>
        <mxCell id="init" value="i = 0&lt;br&gt;count = 0" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="430" y="270" width="240" height="80" as="geometry" />
        </mxCell>
        <mxCell id="loop" value="i &amp;lt; N?" style="rhombus;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="445" y="400" width="210" height="115" as="geometry" />
        </mxCell>
        <mxCell id="check" value="Q[i] входит в&lt;br&gt;заданный интервал?" style="rhombus;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="390" y="610" width="320" height="140" as="geometry" />
        </mxCell>
        <mxCell id="inc" value="count = count + 1" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="50" y="875" width="270" height="75" as="geometry" />
        </mxCell>
        <mxCell id="next" value="i = i + 1" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="450" y="1040" width="220" height="75" as="geometry" />
        </mxCell>
        <mxCell id="pct" value="P = count / N · 100%" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="800" y="820" width="320" height="75" as="geometry" />
        </mxCell>
        <mxCell id="output" value="Вывод count и P" style="shape=parallelogram;perimeter=parallelogramPerimeter;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="800" y="980" width="320" height="75" as="geometry" />
        </mxCell>
        <mxCell id="end" value="КОНЕЦ" style="ellipse;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="870" y="1120" width="180" height="60" as="geometry" />
        </mxCell>
        <mxCell id="f1" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="start" target="input">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f2" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="input" target="init">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f3" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="init" target="loop">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f4" value="Да" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="loop" target="check">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f5" value="Нет" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="loop" target="pct">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f6" value="Да" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="check" target="inc">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f7" value="Нет" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="check" target="next">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f8" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="inc" target="next">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f9" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="next" target="loop">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f10" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="pct" target="output">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f11" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="output" target="end">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
      </root>
    </mxGraphModel>
  </diagram>
</mxfile>flowchart_statistics.drawio…]()
<?xml version='1.0' encoding='utf-8'?>
<mxfile host="app.diagrams.net" modified="2026-12-18T15:00:00.000Z" agent="ChatGPT" version="24.7.17" type="device">
  <diagram id="statistics_analysis" name="statistics_analysis">
    <mxGraphModel dx="1200" dy="1600" grid="1" gridSize="10" guides="1" tooltips="1" connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="1250" pageHeight="1300" math="0" shadow="0">
      <root>
        <mxCell id="0" />
        <mxCell id="1" parent="0" />
        <mxCell id="start" value="НАЧАЛО" style="ellipse;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="460" y="30" width="180" height="60" as="geometry" />
        </mxCell>
        <mxCell id="input" value="Ввод массива Q[]&lt;br&gt;и границ интервала" style="shape=parallelogram;perimeter=parallelogramPerimeter;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="390" y="130" width="320" height="90" as="geometry" />
        </mxCell>
        <mxCell id="init" value="i = 0&lt;br&gt;count = 0" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="430" y="270" width="240" height="80" as="geometry" />
        </mxCell>
        <mxCell id="loop" value="i &amp;lt; N?" style="rhombus;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="445" y="400" width="210" height="115" as="geometry" />
        </mxCell>
        <mxCell id="check" value="Q[i] входит в&lt;br&gt;заданный интервал?" style="rhombus;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="390" y="610" width="320" height="140" as="geometry" />
        </mxCell>
        <mxCell id="inc" value="count = count + 1" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="50" y="875" width="270" height="75" as="geometry" />
        </mxCell>
        <mxCell id="next" value="i = i + 1" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="450" y="1040" width="220" height="75" as="geometry" />
        </mxCell>
        <mxCell id="pct" value="P = count / N · 100%" style="rounded=0;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="800" y="820" width="320" height="75" as="geometry" />
        </mxCell>
        <mxCell id="output" value="Вывод count и P" style="shape=parallelogram;perimeter=parallelogramPerimeter;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="800" y="980" width="320" height="75" as="geometry" />
        </mxCell>
        <mxCell id="end" value="КОНЕЦ" style="ellipse;whiteSpace=wrap;html=1;strokeColor=#000000;fillColor=#FFFFFF;fontColor=#000000;strokeWidth=2;fontSize=18;" vertex="1" parent="1">
          <mxGeometry x="870" y="1120" width="180" height="60" as="geometry" />
        </mxCell>
        <mxCell id="f1" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="start" target="input">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f2" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="input" target="init">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f3" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="init" target="loop">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f4" value="Да" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="loop" target="check">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f5" value="Нет" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="loop" target="pct">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f6" value="Да" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="check" target="inc">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f7" value="Нет" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="check" target="next">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f8" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="inc" target="next">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f9" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="next" target="loop">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f10" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="pct" target="output">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
        <mxCell id="f11" value="" style="edgeStyle=orthogonalEdgeStyle;rounded=0;orthogonalLoop=1;jettySize=auto;html=1;endArrow=block;endFill=1;strokeColor=#000000;fontColor=#000000;strokeWidth=2;fontSize=15;" edge="1" parent="1" source="output" target="end">
          <mxGeometry relative="1" as="geometry" />
        </mxCell>
      </root>
    </mxGraphModel>
  </diagram>
</mxfile>
<img width="2600" height="3300" alt="program_start_menu_data_source" src="https://github.com/user-attachments/assets/7979fc0e-1fc2-4fe3-b057-63a55325f53d" />
[flowchart_statistics.drawio](https://github.com/user-attachments/files/36554415/flowchart_statistics.drawio)

## 💻 Структура программы
Исходные файлы лежат в папке `KP_v_2`:

- `main.c` – диалог с пользователем: приветствие, меню, настройки (`edit_settings`), добавление измерения (`add_measurement`), запуск обработки;
- `process.h` – типы, константы и прототипы функций модуля;
- `pocess.c` – расчёт, контроль, статистика и обработка источника данных.

Функции расчёта и контроля ничего не выводят и не запрашивают. Все функции, кроме `main`, снабжены документирующими комментариями (Doxygen).

Решение использует только материал 1-го семестра: `printf`, `scanf`/`fscanf`, `fopen`/`fclose`, `strcmp`, `snprintf`, `sqrt`, `fabs`, структуры, `enum`, указатели в параметрах.

Настройки:
- `init_config` – настройки по умолчанию.

Расчёт и контроль:
- `calc_quality` – расчёт показателя $Q(X)$;
- `calc_deviation` – на сколько $Q$ выходит за диапазон (знак показывает направление);
- `control_state` – проверка попадания $Q$ в диапазон $[Q_0 - \Delta; Q_0 + \Delta]$ (возвращает код состояния);
- `add_to_window` – скользящее окно FIFO на кольцевом буфере (без сдвига элементов);
- `calc_statistics` – среднее значение, число и процент попаданий в интервал.

Вывод и обработка источника:
- `print_result(x, q, cfg)` – строка таблицы; сама определяет состояние и величину выхода за допуск (выше/ниже);
- `process_source` – открывает файл или `stdin`, в цикле читает значения через `fscanf` (X → Q → контроль → вывод → следующая запись), печатает таблицу, итоги и статистику;
- `append_measurement` – дописывает значение $X$ в конец файла данных (перед числом ставится пробел, чтобы оно не склеилось с последним, существующие данные не меняются).

Ошибки и предупреждения выводятся в `stderr`, таблица, меню и итоги – в `stdout`.

## 🖥️ Управление программой
Меню программы:
1. Обработать файл измерений.
2. Обработать стандартный ввод (`stdin`): значения вводятся через пробел или по одному в строке, конец ввода – Ctrl+Z (Windows) или Ctrl+D (Linux), затем Enter. После конца ввода программа завершает работу, потому что `stdin` закрыт.
3. Добавить измерение в файл: введённое значение $X$ дописывается в конец файла данных.
4. Изменить настройки: подменю «1 – $Q_0$, 2 – допуск $\Delta$, 3 – размер окна FIFO (1–100), 4 – источник данных (имя файла без пробелов, `-` – `stdin`), 5 – назад». Некорректное значение отклоняется, настройка не меняется.
5. Выход.

Без меню программу можно запустить с аргументом командной строки – имя файла или `-` для стандартного ввода:

```
KP_v_2.exe test_data.txt
KP_v_2.exe - < test_data.txt
```

В этом режиме данные обрабатываются сразу, код возврата `0` означает успех, `1` – ошибку (например, файл не найден).

## ▶️ Запуск и проверка

По умолчанию читается файл `test_data.txt` из рабочей папки программы: $Q_0 = 50$, допуск $\pm 5$, окно – 5 значений. Файл `test_data.txt` из репозитория содержит ровно те значения, которые перечислены в таблице ниже, поэтому результат можно воспроизвести:

```
100
112
140
142.25
165
abc
200
```

| $X$ | Ожидаемое $Q$ | Состояние |
|---|---|---|
| 100 | 96.8889 | Отклонение (выше допуска на 41.8889) |
| 112 | 51.5556 | Норма |
| 140 | 42.0000 | Отклонение (ниже допуска на 3.0000) |
| 142.25 | 45.0000 | Норма (граница) |
| 165 | 52.0000 | Норма |
| abc | — | пропускается, учитывается как некорректная запись |
| 200 | 120.0000 | Отклонение (выше допуска на 65.0000) |

Обработано 6 записей, 1 некорректная. Статистика по последним 5 значениям: среднее $Q = 62.1111$, в норме 3 из 5 (60%).

## 👤 Информация о разработчике
- **Студент**: Подтынных Егор Сергеевич
- **Группа**: бИЦТ-262
- **Дисциплина**: Основы программирования и алгоритмизации
- **Руководитель**: О. В. Минакова

