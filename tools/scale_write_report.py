"""Write a reviewable account from completed native evidence; no inferred PASS."""
import json
from pathlib import Path
import sys

from scale_summarize import rows


METHODS = ('fiber_stock', 'direct_indexed', 'xor_majority', 'euler_residual8', 'euler_phase4', 'euler_muted')
LABEL = dict(zip(METHODS, ('Fiber stock', 'Exact compact', 'XOR', 'Euler Residual8', 'Phase4', 'Retrieval off')))


def number(value, digits=3):
    return f'{float(value):.{digits}f}'


def table(lines, headers, data):
    lines += ['| ' + ' | '.join(headers) + ' |', '| ' + ' | '.join('---' for _ in headers) + ' |']
    lines += ['| ' + ' | '.join(map(str, row)) + ' |' for row in data]
    lines.append('')


def main(folder):
    plan = rows(folder / 'plan.csv')
    report = json.loads((folder / 'scale_report.json').read_text(encoding='utf-8'))
    audit = json.loads((folder / 'evidence_audit.json').read_text(encoding='utf-8'))
    profile = folder / 'runtime_control'
    control = json.loads((profile / 'comparison.json').read_text(encoding='utf-8'))
    exact = folder / 'exact_risk_control'
    exact_control = json.loads((exact / 'comparison.json').read_text(encoding='utf-8'))
    direct_reference = folder / 'direct_memory_reference'
    direct_control = json.loads((direct_reference / 'comparison.json').read_text(encoding='utf-8'))
    if len(plan) != 99 or not all(c['status'] == 'MEASURED' for c in plan):
        raise RuntimeError('All 99 recorded cases are required for the final report')
    if report['scale_execution'] != 'MEASURED' or audit['evidence_integrity'] != 'PASS' or control['world_memory_input_decision_identity'] != 'PASS' or exact_control['world_memory_input_decision_identity'] != 'PASS' or direct_control['primary_game_inputs_decisions_and_counters'] != 'PASS':
        raise RuntimeError('Native execution, evidence or runtime identity is incomplete')
    manifest = json.loads((folder / 'manifest.json').read_text(encoding='utf-8-sig'))
    binary = json.loads((folder / 'binary.json').read_text(encoding='utf-8-sig'))
    prof_manifest = json.loads((profile / 'manifest.json').read_text(encoding='utf-8-sig'))
    data = {c['id']: rows(folder / c['path'] / 'summary.csv')[0] for c in plan}
    corrections = {r['id']: r for r in rows(exact / 'corrected_causal_metrics.csv')}
    causal_fields = ('risk_opportunities', 'missed_risk_responses', 'useful_risk_responses',
                     'cue_omissions', 'candidate_omissions', 'retrieval_misses', 'evaluator_evictions')
    for case_id, record in data.items():
        record['primary_evaluator_evictions'] = record['evaluator_evictions']
        if case_id in corrections:
            for field in causal_fields:
                record[field] = corrections[case_id][field]
    active = {r['id']: r for r in rows(folder / 'evidence_audit.csv')}
    days = [c for c in plan if c['category'] == 'day']
    lines = ['# SCALE VALIDATION — фактические результаты', '',
             'Я отвечаю за границу этого вывода: мы выполнили нативную масштабную проверку, '
             'а преимущество Euler и качество персонажей оцениваем отдельно. '
             'Прежний Gate 02 EMPIRICAL NO-GO сохранён без изменения.', '',
             f'Выполнены **99/99** запланированных случаев: 72 сравнения потоков/повторов, '
             '18 суточных сценариев и 9 сценариев по трое игровых суток. '
             f'Отдельно выполнены **{control["cases"]}** повторов без внешнего аудита '
             f'и **{exact_control["cases"]}** повторов для полного журнала причинных свидетельств. '
             f'Дополнительно получены **{direct_control["cases"]}** аудированные Direct reference для проверки значимого состояния памяти. '
             'Это локальные Release x64 измерения OUT FIBER с включённым distance LOD. '
             'HTML, браузер и GitHub Actions не использовались.', '',
             'Ложное убеждение может быть желаемым игровым последствием — это авторская цель основателя. '
             'Поэтому «ложное обвинение» здесь описывает расхождение с физическими событиями, '
             'а не автоматически плохую механику. Мы разделяем верное воспоминание о ложном '
             'свидетельстве, ошибку восстановления памяти и последствия решения. '
             'Само появление таких обвинений не специфично для Euler: они возникают и с точной памятью.', '',
             '## Что именно проверено', '',
             '256, 4 096 и 16 384 NPC; настоящие 1/4/8 рабочих потоков и независимый повтор на 4. '
             'Все 18 групп совпали по миру, памяти, входам, решениям, физическим событиям, '
             'доставленным свидетельствам и финальным отношениям. Конфликты владения не обнаружены. '
             'Это эмпирическая проверка этих запусков; ThreadSanitizer — NOT RUN, '
             'у установленного Windows/MSVC нет его runtime.', '',
             'Один игровой день — 43 200 тиков, 720 секунд симуляции. В каждом суточном запуске '
             'есть отметка 36 000 тиков: 10 минут симуляции, 20 игровых часов. '
             'Трое суток — 129 600 тиков без перескока часов. '
             'Для воспроизводимости зафиксированы отдельные семена 42001/42002/42003; '
             'между длительностями это разные сценарные реализации, а не независимые оценки качества.', '',
             '## Масштабирование рабочих потоков', '',
             'Сравнение 1 800 тиков одного seed; последний столбец — независимый повтор на 4 потоках. '
             'Ниже фактическое wall time цикла симуляции, включая внешний аудит и CSV между тиками. '
             'Инициализация мира и финальная выгрузка не входят в этот счётчик. '
             'Сериализованные commit, доставка и оценщик ограничивают ускорение; '
             'это не обещание линейного масштабирования.', '']
    thread_rows = []
    for n in (256, 4096, 16384):
        for backend in METHODS:
            rs = [data[f'threads_{n}_{w}_{backend}_0'] for w in (1, 4, 8)]
            repeat = data[f'threads_{n}_4_{backend}_1']
            thread_rows.append([n, LABEL[backend], *[number(r['wall_seconds'], 2) for r in rs],
                                number(repeat['wall_seconds'], 2), rs[0]['decisions']])
    table(lines, ['NPC', 'Память', '1 поток, с', '4 потока, с', '8 потоков, с', 'Повтор 4, с', 'Решений в каждом'], thread_rows)
    lines += ['p50/p95/p99 каждого случая находятся в `measurements.csv`, фазы и нагрузки '
              'потоков — в его `timings.csv` и `workers.csv`. '
              'Количество решений и контрольные состояния между потоками совпали.', '',
             '## Десять минут симуляции', '',
             'Это зависимый префикс суточного сценария: 36 000 тиков / 600 секунд симуляции / '
             '20 игровых часов. Время рассчитано непосредственно из первых 36 000 записанных тиков. '
             'Причинные счётчики в затронутых случаях уточнены по полному внешнему журналу; '
             'времена остаются из первичного запуска.', '']
    ten_times = {(r['id'], r['stage']): r for r in rows(folder / 'ten_minute_timings.csv')}
    ten_work = {r['id']: r for r in rows(folder / 'ten_minute_workloads.csv')}
    prefix_rows = []
    for c in days:
        prefix_root = exact if c['id'] in corrections else folder
        cp = next(r for r in rows(prefix_root / c['path'] / 'checkpoints.csv') if r['ticks'] == '36000')
        work, timing = ten_work[c['id']], ten_times[(c['id'], 'complete_tick')]
        prefix_rows.append([c['population'], LABEL[c['backend']], work['final_active_at_think'], work['decisions'],
                            '/'.join(number(timing[k]) for k in ('p50_ms', 'p95_ms', 'p99_ms')),
                            '/'.join(cp[k] for k in ('risk_opportunities', 'missed_risk_responses', 'useful_risk_responses')),
                            cp['false_accusations'] if c['backend'] != 'fiber_stock' else 'N/A'])
    table(lines, ['NPC', 'Память', 'Активных в конце', 'Решений', 'p50/p95/p99, мс',
                  'Возможностей/пропущено/полезных', 'Обвинений без физ. опоры'], prefix_rows)
    lines += ['Все фазы префикса — `ten_minute_timings.csv`, нагрузка — `ten_minute_workloads.csv`.', '',
             '## Суточная нагрузка и время тика', '',
             'Время ниже — полное инструментированное время на часах процессора: сценарная доставка + '
             'нативный шаг. Оно включает внешний оценщик и причинные журналы. '
             'Это не чистое CPU-время и не обещание FPS готовой игры. '
             'Фактические активные NPC считаются перед мышлением: решения + пропуски по расписанию. '
             'Число сущностей постоянно, умершие не оживают.', '']
    workload = []
    for c in days:
        r, a = data[c['id']], active[c['id']]
        workload.append([r['population'], LABEL[r['backend']], a['final_active_at_think'],
                         r['decisions'], r['scheduled_skips'],
                         '/'.join(number(r[k]) for k in ('p50_tick_ms', 'p95_tick_ms', 'p99_tick_ms')),
                         number(r['max_tick_ms'], 1), r['deadline_16_67_misses'], number(r['wall_seconds'], 1)])
    table(lines, ['NPC', 'Память', 'Живых в конце*', 'Решений', 'Пропусков расписания',
                  'p50/p95/p99, мс', 'Макс., мс', '>16,67 мс, тиков', 'Цикл симуляции, с'], workload)
    lines += ['*В начале последнего когнитивного шага. Минимум и среднее активных NPC — в `evidence_audit.csv`. '
              'Длительность всего запуска включает запись внешнего CSV между измеренными тиками.', '',
             '## Причинные решения и убеждения', '',
              'Возможность реакции: NPC получил свидетельство о физически подтверждённом вреде своей команде, событие не старше '
              '300 тиков в текущем окне, враг сейчас не виден, наступил 30-тактовый график запроса. '
              'Report/Investigate/Flee/Engage считаются реакцией, Routine/Aid — пропуском. '
              'Это проверка объявленной задачи, не универсальный оптимум поведения. '
              '«Полезное» требует поддержанного события и смены действия относительно того же состояния без recall. '
              'Несколько возможностей могут относиться к одному удару. '
              'Обвинение здесь считается, когда recall поднял опасность на основании '
              'неподдержанного физически вреда, враг не виден и выбрано Report/Investigate. '
              'Это не счётчик всех ложных действий остальных подсистем. '
              'Доставленное свидетельство может быть прямым наблюдением или ретрансляцией; '
              'это не исключительно счётчик очевидцев.', '',
              'В первичном внешнем журнале на высокой плотности обнаружены вытеснения из кольца 128 записей. '
              'Исходные результаты и времена сохранены. Для затронутых сценариев выполнен отдельный повтор '
              'с динамическим журналом всех физически поддержанных событий вреда в текущем окне, '
              'без вытеснения. Мир, память, входы, решения и остальные контрольные счётчики совпали. '
              'В таблицах ниже причинные счётчики для этих сценариев взяты из этого дополнения; '
              'времена и ресурсы относятся к первичным запускам. Все исходные/уточнённые значения '
              'сопоставлены в `exact_risk_control/corrected_causal_metrics.csv`. '
              'Для коротких одинаковых потоковых сценариев достаточно одного 4-worker повтора '
              'на каждый ранее проверенный идентичный поток событий.', '']
    quality = []
    for c in days:
        r = data[c['id']]
        stock = r['backend'] == 'fiber_stock'
        quality.append([r['population'], LABEL[r['backend']], r['risk_opportunities'],
                        r['missed_risk_responses'], r['useful_risk_responses'] if not stock else 'N/A',
                        r['false_matches'] if not stock else 'N/A', r['source_errors'] if not stock else 'N/A',
                        r['false_accusations'] if not stock else 'N/A',
                        r['false_reputation_commits'] if not stock else 'N/A', r['wrong_attacks']])
    table(lines, ['NPC', 'Память', 'Возможностей', 'Пропущено', 'Полезных смен', 'Ошибка факта',
                  'Ошибка источника', 'Обвинений без физ. опоры', 'Ошибочных commit отношений', 'Удары по своим'], quality)
    lines += ['У Stock сохранена исходная native history/policy. Его нули в recall-зависимых '
              'счётчиках структурны: этот путь не выдаёт декодированный факт и обвинение нашего адаптера. '
              'Поэтому таблица показывает N/A, а не идеальную репутацию. Риск-реакции и реальные удары '
              'измерены и для Stock. Между разными backend миры расходятся: знаменатели возможностей '
              'также различаются, простое сравнение числа ошибок не доказывает преимущество.', '',
              'Репутационные commit — вызовы авторитетного пути изменения grudge/trust. '
              'При уже достигнутом пределе trust повторный commit может не изменить значение; '
              'это не счётчик уникальных испорченных отношений. Конечные значения сохранены отдельно.', '',
              'Retrieval off сохраняет обновление хранилища, транспорт, восприятие, физику, движение '
              'и планировщик, но запрещает извлечение. Это абляция использования памяти; '
              'она не удаляет RAM и не обнуляет стоимость записи. После разных действий траектории '
              'могут расходиться. Дополнительно каждое решение сравнивается с shadow-policy в том же состоянии.', '',
              'Примеры из исполняемой симуляции:', '']
    for backend, kind in [('euler_residual8', 'useful_risk_response'), ('euler_muted', 'missed_risk_response'), ('direct_indexed', 'false_accusation')]:
        case_id = f'day_256_4_{backend}_0'
        example = next((r for r in rows(folder / 'runs' / case_id / 'decisions.csv') if r['kind'] == kind), None)
        if example:
            event = (f'полученное свидетельство {example["witnessed_subject"]} → {example["witnessed_object"]}, '
                     f'тик события {example["witnessed_tick"]}; recall отсутствует' if kind == 'missed_risk_response' else
                     f'восстановленный факт {example["subject"]} → {example["object"]}; '
                     f'поддержан восприятием={example["supported_by_perception"]}, физически={example["physically_supported"]}')
            lines.append(f'- {LABEL[backend]}: NPC {example["npc"]}, тик {example["tick"]}, '
                         f'{example["actual"]}; действие без recall в том же состоянии '
                         f'{example["without_memory"]}; {event}. Тип: {kind}.')
            if kind == 'false_accusation':
                bond = next((r for r in rows(folder / 'runs' / case_id / 'relationships.csv')
                             if r['npc'] == example['npc'] and r['peer'] == example['subject']), None)
                if bond:
                    lines.append(f'  В конце дня у этого NPC: grudge={bond["grudge"]}, '
                                 f'trust к {bond["peer"]}={bond["trust"]}. '
                                 'Это конечное состояние отношений; сценарий может повторно подкреплять свидетельства.')
    lines += ['', '## Ресурсы и потери информации', '',
              'Одинаковый лимит эпизодической модели — 4 096 байт/NPC, фактически занятые объёмы '
              'могут быть меньше. Включены Node, 32 локальные личности, cue, transport, '
              'общий словарь и таблицы. Одновременно в поиске не более 8 личностей '
              '(24 кандидата отношения + 8 источника). Полная популяция не перебирается на каждый recall. '
              'Мир учитывает navigation, Actor/history, Bank, очереди и выделения планировщика; '
              'общие исходные поля Actor остаются зарезервированы для всех методов. '
              'Это консервативный учёт ёмкостей: заголовок Codec (48 байт на весь мир) '
              'дважды включён в фиксированный расход модели, одинаково для всех методов. '
              'Эта погрешность сохранена в первичных данных и не скрывается как точный heap bill. '
              'Allocator headers и занятые страницы OS stacks отдельно не разложены, '
              'но входят в измеренную память процесса.', '']
    memory = []
    for c in days:
        r = data[c['id']]
        memory.append([r['population'], LABEL[r['backend']], r['dimensions'],
                       number(int(r['model_bytes']) / int(r['population']), 1), r['shared_dictionary_bytes'],
                       number(int(r['world_bytes']) / 1048576),
                       number((int(r['world_bytes']) + int(r['model_bytes'])) / 1048576),
                       number(int(r['process_peak_working_set']) / 1048576), r['query_new_calls'] + '/' + r['update_new_calls']])
    table(lines, ['NPC', 'Память', 'D', 'Модель/NPC, Б', 'Общий словарь, Б', 'Мир, MiB',
                  'Мир+модель, MiB', 'Пик процесса, MiB', 'new запрос/запись'], memory)
    losses = []
    for c in days:
        r = data[c['id']]
        losses.append([r['population'], LABEL[r['backend']], r['perceived'], r['missed_event_observations'],
                       r['identity_drops'], r['cue_omissions'], r['candidate_omissions'], r['retrieval_misses'],
                       r['expired_events'], r['stale_claims'], r['contradictions'], r['relays'], r['native_social_meetings']])
    table(lines, ['NPC', 'Память', 'Доставлено', 'Пропуск сенсора', 'Отказ записи по ID', 'Потеря cue',
                  'Нет кандидата', 'Recall miss', 'Истекло', 'Старые сообщения', 'Отрицат. доставки', 'Ретрансляции', 'Соц. встречи'], losses)
    lines += ['Пропуск сенсора посчитан после геометрической проверки, когда расписание не допускает '
              'наблюдение. Ограниченный spatial scan отдельно считает число срабатываний лимита; '
              'точное число отброшенных им видимых сущностей — NOT MEASURED. '
              'Повторные наблюдения личности (`reencounters`) не равны социальным встречам. '
              'Отказы по ID считаются по попыткам записи события, а не по уникальным людям. '
              '`expired_events` считает принятые вклады при сбросе окна, включая signed updates; '
              'это не число уникальных забытых убеждений. '
              '`contradictions` считает доставки с отрицательной полярностью в текущем окне, '
              'включая повторные доставки. Это не подтверждение, что NPC исправил убеждение. '
              'Полные счётчики, число all-tick allocations и таблицы Bank/идентичностей/транспорта '
              'сохранены в `measurements.csv`; конечные grudge/trust/meetings — в каждом `relationships.csv`.', '',
              '## Контроль стоимости внешнего аудита', '',
              '18 повторов полной суточной нагрузки: тот же seed 42002, 43 200 тиков, 4 потока. '
              'Во всех совпали мир, память, входы, решения и контрольные счётчики. '
              'Внешние evidence maps, оценка причинных ошибок и причинные журналы отключены; '
              'Спящие по расписанию сенсоры отклоняются до geometry/LOS: входы остаются теми же, '
              'но точное число пропущенных наблюдений здесь NOT MEASURED. '
              'Таймеры, ownership checks, shadow-policy и CSV тиков остались. '
              'Нулевые качественные счётчики этого режима означают NOT MEASURED.', '']
    profile_rows = []
    for c in rows(profile / 'plan.csv'):
        r = rows(profile / c['path'] / 'summary.csv')[0]
        before = data[c['id']]
        profile_rows.append([r['population'], LABEL[r['backend']], number(before['p99_tick_ms']),
                             '/'.join(number(r[k]) for k in ('p50_tick_ms', 'p95_tick_ms', 'p99_tick_ms')),
                             number(r['max_tick_ms'], 1),
                             number(1000 * float(r['query_total_ms']) / max(1, int(r['queries']))),
                             number(1000 * float(r['update_total_ms']) / max(1, int(r['updates']))),
                             number(r['process_cpu_ms'], 1),
                             'PASS'])
    table(lines, ['NPC', 'Память', 'Аудит p99, мс', 'Без аудита p50/p95/p99, мс', 'Макс., мс',
                  'Средний recall, мкс', 'Средняя payload-запись, мкс', 'CPU процесса, мс', 'Состояния совпали'], profile_rows)
    lines += ['## Где Euler выигрывает или проигрывает в этих измерениях', '',
              'Ниже сопоставлены реальные суточные запуски. Средняя задержка запроса относится '
              'к собственному потоку запросов каждого метода: после разных действий эти потоки '
              'могут различаться. Это инженерное сравнение, не изолированный микробенчмарк и '
              'не причинная оценка превосходства игровых решений.', '']
    comparisons = []
    for n in (256, 4096, 16384):
        direct = data[f'day_{n}_4_direct_indexed_0']
        euler = data[f'day_{n}_4_euler_residual8_0']
        direct_q = 1000 * float(direct['query_total_ms']) / max(1, int(direct['queries']))
        euler_q = 1000 * float(euler['query_total_ms']) / max(1, int(euler['queries']))
        saved = int(direct['model_bytes']) - int(euler['model_bytes'])
        total_direct = int(direct['world_bytes']) + int(direct['model_bytes'])
        comparisons.append([n, number(direct_q), number(euler_q), number(euler_q / direct_q if direct_q else 0, 1),
                            number(saved / 1048576), number(100 * saved / total_direct, 2),
                            direct['false_matches'] + '/' + euler['false_matches'],
                            direct['source_errors'] + '/' + euler['source_errors']])
    table(lines, ['NPC', 'Exact recall, мкс', 'Residual8 recall, мкс', 'Отношение задержек',
                  'Экономия модели, MiB', 'Экономия мира+модели, %', 'Ошибки факта Exact/Euler',
                  'Ошибки источника Exact/Euler'], comparisons)
    lines += ['Время восстановления, занимаемые байты и ошибки принятого факта показаны раздельно. '
              'Влияние интерференции, signed cancellation и root-filter потерь в каждом ложном '
              'восстановлении здесь не изолировано: объявлять все такие ошибки одной интерференцией нельзя. '
              'Отказы личности, потерянные cue, кандидаты и пропуски сенсоров приведены отдельно; '
              'сам рост популяции не означает рост допустимого числа локальных личностей. '
              'Изменение количества обвинений не объявляется преимуществом характера или качества.', '']
    lines += ['Проверка состояния Direct требует отдельного пояснения. В исходной записи Fact '
              '24 байта, из них 22 — поля, а 2 — выравнивание. Legacy digest хеширует и эти '
              'служебные байты. Первый контроль на 4096 NPC остановился на несовпадении raw digest. '
              'Повтор с чтением реальных данных показал идентичный `direct_state.csv` '
              '(поля всех записей, roots, курсор, число записей и summary), но разное выравнивание; '
              'мир, входы и решения также совпали. Неудавшийся контроль сохранён в '
              '`runtime_control_raw_checksum_mismatch`.', '',
              'Для Direct используются измеренные аудированные reference с теми же сценариями '
              'и новый read-only digest значимого состояния; дополнительно совпадают SHA256 '
              'всех строк `direct_state.csv`. Все старые raw checksum сохранены. '
              'Для остальных представлений остаётся строгое сравнение исходного memory digest. '
              'Результаты reference и связь с исходными случаями — `direct_memory_reference/primary_bridges.csv`. '
              'Диагностика выполняется после измеренного цикла, не меняет payload и не участвует '
              'в принятии решений. В заголовок Memory добавлено только friend-объявление для '
              'этого чтения; арифметика, store, retrieve, layout и игровые параметры не менялись.', '',
              'Средний recall включает выбор ограниченных кандидатов и оба канала. Payload-запись '
              'измеряет store; доставка, локальные ID и транспорт входят в остальные фазы. '
              'p50/p95/p99 perception, memory adapter/query, memory store, decision, movement, commit '
              'и остальных фаз находятся в `timings.csv` каждого запуска. Вложенные actor-фазы — '
              'суммы elapsed durations по агентам, их нельзя складывать с wall time параллельного тика. '
              'Распределение задержек самих запросов — `query_histogram.csv` (степенные корзины). '
              'Распределение работы по потокам и GetThreadTimes CPU totals — `workers.csv`; '
              'CPU accounting Windows грубый, нули не означают отсутствие работы. '
              'В дополнительных повторах `whole_thread_os_cpu_ms` снимается за весь запуск '
              'и включает служебную работу потока; worker 0 также выполняет serial commit. '
              '`process_cpu_ms` измеряет суммарное kernel+user CPU-время процесса. '
              'CPU p50/p95/p99 отдельно от wall latency и неинструментированный production frame — NOT RUN.', '',
              '## Трое игровых суток', '']
    extended = []
    for c in plan:
        if c['category'] != 'extended':
            continue
        r, a = data[c['id']], active[c['id']]
        extended.append([r['population'], LABEL[r['backend']], r['ticks'], a['final_active_at_think'],
                         r['decisions'], r['risk_opportunities'], r['missed_risk_responses'],
                         r['false_accusations'], r['false_reputation_commits'], r['primary_evaluator_evictions'] + '/' + r['evaluator_evictions'],
                         number(r['wall_seconds'], 1)])
    table(lines, ['NPC', 'Память', 'Тиков', 'Живых в конце', 'Решений', 'Возможностей', 'Пропущено',
                  'Ложных обвинений', 'Ошибочных commit', 'Вытеснений первич./контроль', 'Время, с'], extended)
    lines += ['## Границы вывода', '',
              '- Старый NO-GO сохранён; преимущество фазовой памяти не установлено. '
              'Один seed на длительность, общий бюджет и реальные миры дают инженерное сравнение, '
              'не статистическое доказательство лучшего игрового AI.',
              '- Нынешняя память сбрасывает содержимое и карту личностей каждые 600 тиков: '
              '10 секунд симуляции / 20 игровых минут. Прогон на трое суток не означает '
              'воспоминание трёхдневной давности. Grudge/trust может пережить окно как состояние Actor; '
              'устойчивая личность и обучение достоверности источника не проверены.',
              '- Ошибки факта/источника — несоответствие доступным положительным свидетельствам. '
              'Exact точно восстанавливает общие для методов семантические поля; время квантовано '
              'по 150 тиков (5 игровых минут), место — по общей сетке. Это не oracle всего мира. '
              'Ложное обвинение — решение без физической опоры. Это разные величины. '
              'Преднамеренное художественное качество слухов и характеров требует отдельной оценки игроком; '
              'в этой серии оно не было критерием приёмки.',
              '- Отсутствие ударов по своим, если оно наблюдается, связано в том числе с неизменными '
              'нативными ограничениями атак; recall не разрешает нападать на невидимую цель.',
              '- Размер D выбран заранее объявленным правилом бюджета. Между популяциями меняется '
              'амортизация общего словаря, а иногда и D; кривую времени нельзя целиком приписывать '
              'планировщику или одной численности NPC.',
              '- У тестовых отрицательных сообщений совпадают участники и заявленное время, '
              'но место claim берётся из текущей позиции говорящего. При переходе в другую '
              'ячейку места это уже другой семантический ключ. Счётчик отрицательных доставок '
              'не доказывает отмену того же закодированного факта или устойчивое обучение опровержениям.',
              '- Независимая репликация, активный ragdoll, emergence и универсальный интеллект — NOT RUN/NOT TESTED.', '',
              '## Воспроизводимость', '',
              f'- Основной измеренный исходник: `{manifest["source_revision"]}`; '
              f'бинарный SHA256: `{binary["sha256"]}`.',
              f'- Runtime control: `{prof_manifest["source_revision"]}`; '
              f'бинарный SHA256: `{prof_manifest["binary_sha256"]}`.',
              f'- Дополнение exact risk: `{json.loads((exact / "manifest.json").read_text(encoding="utf-8-sig"))["source_revision"]}`; '
              'его бинарный hash и граница исправления записаны в `exact_risk_control/manifest.json`.',
              f'- CPU: {manifest["cpu"]}; ядер {manifest["cores"]}, логических {manifest["logical_processors"]}; '
              f'ОС: {manifest["os"]} {manifest["os_version"]}.',
              '- Все старые файлы `results/gate02` сверены по SHA256; арифметика Euler, store/retrieve '
              'памяти не менялись. Единственное дополнение заголовка Memory — read-only diagnostic friend. '
              'Частичные серии прежних исправлений сохранены отдельно и не включены '
              'в принятые 99 запусков.',
              '- Исходный OUT FIBER и Unity не изменялись. Копия адаптера, patch и upstream hashes '
              'позволяют проверить границу изменений.',
              '- Полный повтор: `VERIFY_EULER_PHASE_SCALE.cmd`; без лимита времени по указанию основателя. '
              'Не запускать одновременно с другой измеряемой CPU-нагрузкой. '
              'Runtime control и полный внешний журнал: `VERIFY_EULER_PHASE_RUNTIME.cmd '
              '-EvidenceDirectory <папка новой основной серии>`. Оболочка сама подключает MSVC x64; '
              'существующие контрольные результаты не перезаписываются.', '',
              'Файлы `plan.csv`, `scale_report.json`, `evidence_audit.json`, `determinism.csv`, '
              '`causal_trace_determinism.csv`, `measurements.csv`, `timings.csv`, '
              '`exact_risk_control/corrected_causal_metrics.csv` и журналы каждого '
              'запуска содержат проверяемые исходные измерения. `.csv.gz` — проверенное без потерь '
              'сжатие, raw SHA256 записаны в `compressed_evidence.json`.', '']
    destination = folder / 'SCALE_VALIDATION_RESULTS.md'
    destination.write_text('\n'.join(lines), encoding='utf-8')
    print(destination)


if __name__ == '__main__':
    main(Path(sys.argv[1]).resolve())
