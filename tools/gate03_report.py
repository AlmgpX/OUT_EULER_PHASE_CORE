"""Report measured Gate03 prototypes with distinct mathematical/game conclusions."""
from pathlib import Path
import csv
import hashlib
import json
import statistics as st
import subprocess
import sys

root=Path(sys.argv[1]).resolve()
def rows(name):
    with (root/name).open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def table(lines,headers,data):
    lines.extend(['| '+' | '.join(headers)+' |','| '+' | '.join(['---']*len(headers))+' |'])
    lines.extend('| '+' | '.join(map(str,r))+' |' for r in data)
    lines.append('')

tests=json.loads((root/'ab_tests.json').read_text())
oracle=json.loads((root/'independent_oracle.json').read_text())
if tests['status']!='PASS' or oracle['status']!='PASS' or oracle['rows']!=8192:raise RuntimeError('A/B verification incomplete')
ops=rows('operators.csv');policy=rows('policy.csv');game=rows('game_memory.csv');inter=rows('interference.csv');tasks=rows('memory_tasks.csv')
if len(ops)!=49 or len(policy)!=8192 or len(game)!=35 or len(inter)!=448:raise RuntimeError('Incomplete measurement matrix')
replay=[]
for method in sorted({r['method'] for r in game}):
    pair=[r for r in game if r['method']==method and r['seed']=='34001' and r['scenario']=='0']
    if len(pair)!=2:raise RuntimeError('Missing replay')
    fields=('world_digest','input_hash','decision_hash','physical_hash','memory_digest','observed','queries','accepted','decisions','action_changes','dropped','expired','trust_changes')
    if any(pair[0][f]!=pair[1][f] for f in fields):raise RuntimeError('Replay mismatch')
    replay.append({'method':method,'status':'PASS','fields':list(fields)})
if any(int(r['model_bytes'])>24*4096 for r in game):raise RuntimeError('Model cap exceeded')
if any(int(r['query_new']) or int(r['store_new']) for r in game):raise RuntimeError('Unexpected memory hot-path allocation')
frozen=json.loads((root/'manifest.json').read_text())['frozen_revision']
guard=['include','src','gate02','results/gate02','results/gate02_scale*']
subprocess.run(['git','diff','--quiet',frozen,'--',*guard],check=True)
inputs=json.loads(Path('gate03/inputs/manifest.json').read_text(encoding='utf-8-sig'))
for record in inputs:
    if hashlib.sha256((Path('gate03/inputs')/record['file']).read_bytes()).hexdigest()!=record['sha256']:raise RuntimeError('Original input modified')
methods=sorted({r['method'] for r in game})
primary=[r for r in game if r['repeat']=='0']
judgments={
 'MATHEMATICAL EXACTNESS':'Verified for accepted bounded ring operations and supported symbolic monomials; not arbitrary real inputs',
 'REPRESENTATION COMPACTNESS':'36 B algebraic element vs 64 B eight ordinary int32 rationals; narrower than that control only; phase index is 2 B for four coordinates',
 'COMPUTATIONAL COST':'Measured Release batch timings; source arithmetic/access counters are not retired hardware instructions',
 'MDLP POLICY QUALITY':'No quality advantage established; dimensionless normalization preserves native policy; lossy linear quantization reported separately',
 'GAME MEMORY QUALITY':'Bounded tasks and small native worlds measured; no established overall advantage, psychology or learned transfer',
 'population_stress':'NOT RUN: Gate03 order excludes large stress until operator benefit is justified',
 'historical_results':'UNCHANGED', 'input_preservation':'7/7 byte hashes match', 'native_replays':replay}
(root/'gate03_report.json').write_text(json.dumps(judgments,indent=2)+'\n')
lines=['# GATE 03 — точные базисы, фактические результаты','',
       '**Автор концепции: Alex Merqury.** Я отвечаю за реализацию и границы этих измерений. '
       'Два исходных текста и пять изображений сохранены побайтно с SHA256. '
       'Старые исходники/результаты Gate 01/02 и прежний NO-GO не изменены.','',
       '## Математическая точность','',
       f'Нативных утверждений A/B: **{tests["assertions"]}**. Независимый Fraction-эталон '
       'в базисе Q(i,√3,√5) подтвердил **8192/8192** результатов. '
       'Проверены φ⁵, φ¹⁰, ζ⁶, ζ¹², сумма трёх корней, канонизация, кольцевые законы, '
       'обратимость фазового связывания, переполнения и несовместимые размерности. '
       'Преднамеренная фазовая мутация должна отклоняться отдельным CTest.', '',
       'Восьмикоэффициентный Element — Z[1/2,φ,ζ₁₂] с int32 коэффициентами и общим '
       'двоичным знаменателем. Операция точна, если принята; исключение обнаруживает '
       'выход из объявленного диапазона. Возможен отказ из-за промежуточного int64 '
       'даже при теоретически малом конечном результате. Это конечная арифметика, '
       'не точное представление всех вещественных чисел.', '',
       'DIMENSIONAL_BASIS хранит рациональные размерности (L,M,T,Q,Θ) и показатели '
       'формальных ħ,c,G,kB,ε₀,ħ_eff,π. Проверены планковские длина/масса/время/температура '
       'и заряд в явно выбранной конвенции. Физические импульс, энергия, время, действие '
       'нормализуются и восстанавливаются символически. CODATA и неопределённости '
       'лежат отдельно; их распространение — NOT IMPLEMENTED. Суммы разных единиц '
       'отклоняются; суммы одинаковой размерности с разными мономами требуют более '
       'широкого представления и тоже явно отклоняются.', '',
       'U(S)=exp(iS/A₀) сохраняется как формальная безразмерная фаза. Для '
       'S=πA₀r дискретизация возвращает индекс Z₁₂, winding и точный рациональный '
       'остаток. Ошибка индекса без остатка — до π/12. Общие floating-входы используют '
       'другой, явно приближённый тип результата. φ и π не подменяются числом 1.', '',
       '## Компактность и стоимость A','',
       'Семь повторов по 100000 независимых операций на фиксированных 256 парах '
       'входов, seed 32001. Ниже медиана ns/op между пакетами, не p99 отдельного '
       'вызова. Результаты потребляются checksum. Разные области представимых '
       'значений не дают считать индексы фаз эквивалентом полного кольца.','']
opdata=[]
for method in dict.fromkeys(r['method'] for r in ops):
    data=[r for r in ops if r['method']==method]
    opdata.append([method,data[0]['bytes_per_state'],data[0]['states_in_4096'],f'{st.median(float(r["ns_per_operation"]) for r in data):.3f}'])
table(lines,['Операция','Б/состояние','В 4096 Б','Медиана ns/op'],opdata)
lines+=['36 байт против 64 относятся к текущей восьмирациональной реализации. '
        'Упакованная специализированная рациональная форма с общим двоичным '
        'знаменателем может совпасть с нашим layout: абсолютное преимущество над '
        'рациональными методами не доказано. Float32 complex — приближённый контроль. '
        'Source counters в `source_cost.csv` считают выбранные операции коэффициентов '
        'и обращения к массивам, а столбец compare — оценку проверок. Это не hardware '
        'instruction/cache counters; PMU/disassembly counts — NOT RUN.', '',
        '## MDLP policy B','',
        'Исходный скопированный FIBER Bank сохранён: int4 context, int8 gates/residuals. '
        'Seed 33001, 8192 фиксированных состояний, свежий Mind на каждое решение. '
        'Голод/опасность/здоровье здесь безразмерны. «12» ниже — линейное квантование '
        'этих скаляров, а не придуманное физическое действие.','']
pdata=[]
for field in ('original','unit_roundtrip','linear12_quantized','actionbasis_off'):
    agree=sum(r[field]==r['teacher'] for r in policy);changed=sum(r[field]!=r['original'] for r in policy)
    pdata.append([field,agree,len(policy),changed])
table(lines,['Входной путь','Совпал с teacher','Всего','Изменил native action'],pdata)
lines+=['Teacher — собственная процедурная функция Bank, а не эталон качества игрока. '
        'Проверка ActionBasis off сохраняет те же безразмерные входы. Физическая '
        'проверка размерностей идёт отдельно: удаление этого слоя утрачивает защиту '
        'от неверных единиц, не создаёт улучшение AI. Подготовка unit roundtrip '
        'включена в его диагностическое время; это не рекомендуемый горячий путь NPC.', '',
        '## Ограниченная память C','',
        'После проверки A/B выполнены 28 нативных случаев (24 NPC × 720 тиков, '
        'LOD on, 1 worker, два seed, два сценария, семь методов) и семь независимых '
        'повторов. У повторов совпали мир, входы, решения, физические события и '
        'значимое состояние памяти. Физика, Bank и единственный commit World '
        'не менялись. Сценарий наносит начальный вред в одном случае; другой '
        'ограничивается слухом. Затем задаются сообщения, отзыв и новая пара участников. '
        'Сценарий не задаёт NPC правильное действие.', '',
        'Одинаковый лимит 4096 Б/NPC включает ключи, дедупликацию, доверие, cue и '
        'хранилище; таблицы float-фаз включены в объект каждого метода. Максимум '
        '96 координат может оставлять свободные байты у компактных контролей. '
        'Phi-off сохраняет тот же layout и является абляцией, не оптимизированным '
        'рациональным конкурентом. Scratch транзакции — до 3456 Б на serial-вызов; '
        'не приписываем его каждому постоянно живущему NPC. Аллокатор/OS stack pages '
        'в детальный ledger не включены.','']
gdata=[]
for method in methods:
    data=[r for r in primary if r['method']==method]
    query=sum(float(r['query_ns']) for r in data)/sum(int(r['queries']) for r in data)/1000
    store=sum(float(r['store_ns']) for r in data)/max(1,sum(int(r['observed']) for r in data))/1000
    gdata.append([method,int(data[0]['model_bytes'])//24,data[0]['dimensions'],sum(int(r['observed']) for r in data),sum(int(r['action_changes']) for r in data),sum(int(r['trust_changes']) for r in data),sum(int(r['dropped']) for r in data),f'{query:.2f}',f'{store:.2f}'])
table(lines,['Метод','Модель/NPC Б','D','Доставок','Смен действий','Обновлений trust','Отказов/вытеснений','Recall мкс','Store мкс'],gdata)
lines+=['Query/store C не вызвали C++ new. Память принимает только доставленные '
        'свидетельства, truth hook лишь хеширует внешний журнал. Доверие снижается '
        'по полученному отзыву сообщения: это заданное социальное правило, '
        'не самостоятельно выученная достоверность. Смена действия сама по себе '
        'не считается улучшением. Вариант recall-off сохраняет записи и движение.', '',
        'Точные тесты различили отсутствие, нулевую сумму при наличии вкладов, '
        'вклады обеих полярностей и явный отказ из-за overflow. Оба знака в общем '
        'счётчике не доказывают противоречие об одном конкретном событии. '
        'Последнее проверяется отдельным целевым тестом. Forgetting — dyadic half '
        'каждые 120 тиков и сброс каждые 600; trust может жить дольше.','',
        '## Интерференция и новые сочетания','',
        '16 seed × четыре нагрузки × семь методов, одинаковые публичные cue и '
        'shortlist из восьми субъектов. Для каждой строки 16 запросов и 16 запросов '
        'с невстречавшимся объектом. Oracle ранжирует только доставленные '
        'положительные свидетельства. Это задача восстановления ассоциаций; '
        'новый объект должен вызвать отказ, а не выдуманный опыт.','']
idata=[]
for method in methods:
    data=[r for r in inter if r['method']==method]
    total=lambda field:sum(int(r[field]) for r in data)
    idata.append([method,total('queries'),total('exact_target'),total('correct_accept'),total('false_accept'),total('abstained'),total('unseen_accept'),total('dropped')])
table(lines,['Метод','Запросов','Однозначных целей','Верных принятых','Ошибочных принятых','Отказов recall','Принят новый объект','Отказов/вытеснений'],idata)
lines+=['В этой серии у источников одинаковая исходная надёжность, поэтому φ '
        'равномерно масштабирует веса. Его отличие может идти через фиксированный '
        'порог принятия, а не новое понимание. Записи ограничены тем же бюджетом и '
        'могут вытесняться; это видно в последнем столбце. Source/time отсутствуют '
        'в ассоциативном ключе C: provenance-specific recall не реализован. '
        'Обобщение знания на новые задачи, устойчивую личность, полезность ложных '
        'убеждений для игрока эта проверка не устанавливает.', '',
        '## Пять отдельных выводов','']
table(lines,['Критерий','Результат'],[[k,judgments[k]] for k in ('MATHEMATICAL EXACTNESS','REPRESENTATION COMPACTNESS','COMPUTATIONAL COST','MDLP POLICY QUALITY','GAME MEMORY QUALITY')])
lines+=['## Не выполнено и границы','',
        '- Большой стресс-тест — NOT RUN по приказу до обоснования преимуществ оператора.',
        '- PMU retired instructions/cache misses и проверка на другом CPU — NOT RUN; права/драйвер PMU не настраивались, есть Release timing и source proxy.',
        '- Произвольный symbolic exp/log/e, деление на произвольный элемент кольца, неограниченные коэффициенты и точные произвольные вещественные входы — NOT IMPLEMENTED; вне разрешённых операций прототипа.',
        '- Уникальная причинная атрибуция интерференции против потерь cue и рейтинга источника, обучение credibility и перенос опыта на новую задачу — NOT ESTABLISHED. Исходные журналы позволяют проверять конкретные случаи.',
        '- Сравнение со всеми оптимизированными VSA/FHRR реализациями и поиск новизны — NOT RUN. [Plate HRR](https://pages.ucsd.edu/~msereno/170/readings/06-Holographic.pdf) и [обзор VSA](https://arxiv.org/abs/2111.06077) описывают существующие binding/superposition; наш кандидат исследует конкретную конечную алгебру.',
        '- [Milne](https://www.jmilne.org/math/Books/FT0.pdf) — теория циклотомических полей; [NIST CODATA 2022](https://physics.nist.gov/cuu/Constants/Table/allascii.txt) — справочные значения и неопределённости. Выбор единиц не является новым физическим законом.', '',
        'Исходный revision и бинарные SHA256: `manifest.json`, `binaries.json`. '
        'Полный повтор — `VERIFY_EULER_PHASE_GATE03.cmd`. Нативные тесты — '
        '`native_tests.log`; все этапы — `plan.csv`. Не объединяем эти результаты '
        'в одно слово PASS и не меняем прежний Gate 02 NO-GO.','']
(root/'GATE03_RESULTS.md').write_text('\n'.join(lines),encoding='utf-8')
# Content hashes describe every output emitted so far; exclude their own manifest and mutable plan.
hashes={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(root.iterdir()) if p.is_file() and p.name not in ('plan.csv','evidence_hashes.json')}
(root/'evidence_hashes.json').write_text(json.dumps(hashes,indent=2)+'\n')
print(root/'GATE03_RESULTS.md')
