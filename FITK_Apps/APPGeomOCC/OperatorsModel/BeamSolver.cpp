/*
实现横梁求解器的完整调用流程，使用 FastCAE 的 OpenRadioss 求解器

starter_win64.exe : 读取模型、材料、载荷，检查计算模型
engine_win64.exe: 执行有限元求解计算
th_to_csv_win64.exe: 将节点位移转换为临时 CSV，读入内存后清理
*/
#include "BeamSolver.h"
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <cmath>

namespace BeamSolver
{
    constexpr int elementCount = 20;
    constexpr int nodeCount = elementCount + 1;

    // 错误处理函数
    static void require(bool ok, const QString &text)
    {
        if (!ok)
            throw text;
    }

    /**
     * run: 调用外部求解器
     * root: 求解器安装目录
     * job: 当前计算任务所在工作目录
     * exe: 求解器可执行文件名
     * args: 程序启动所需要的参数
     * expected: 下一步需要读取的临时文件名
     */
    static void run(const QDir &root, const QDir &job, const QString &exe,
                    const QStringList &args, const QString &expected)
    {
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("RAD_CFG_PATH", root.filePath("hm_cfg_files"));
        env.insert("RAD_H3D_PATH", root.filePath("extlib/h3d/lib/win64"));
        env.insert("OMP_STACKSIZE", "400m");
        env.insert("OMP_NUM_THREADS", "1");
        QStringList paths{root.filePath("extlib/hm_reader/win64"), env.value("RAD_H3D_PATH"),
                          root.filePath("extlib/intelOneAPI_runtime/win64"), env.value("PATH")};
        env.insert("PATH", paths.join(';'));
        QProcess p;
        p.setWorkingDirectory(job.absolutePath());
        p.setProcessEnvironment(env);
        p.setProcessChannelMode(QProcess::MergedChannels);
        const QString program = root.filePath("exec/" + exe);
        require(QFileInfo(program).isFile(), "找不到求解程序 " + program);
        p.start(program, args);
        const bool started = p.waitForStarted(5000);
        require(started, exe + " 启动失败，" + p.errorString());
        if (!p.waitForFinished(60000))
        {
            p.kill();
            p.waitForFinished(3000);
            throw exe + " 求解超时或进程出错";
        }
        // 只在内存中检查运行信息，出错时直接向界面返回原因。
        const auto log = p.readAllStandardOutput();
        require(p.exitStatus() == QProcess::NormalExit, exe + " 运行中断");
        require(p.exitCode() == 0, exe + " 退出码为 " + QString::number(p.exitCode()));
        require(QFileInfo(job.filePath(expected)).size() > 0, exe + " 未生成有效的 " + expected);
        if (!exe.startsWith("th_to_csv"))
            require(log.contains("NORMAL TERMINATION"), exe + " 未报告正常结束");
    }

    // Radioss 卡片采用定宽字段。整数和方向占 10 列，实数占 20 列。
    static QByteArray i10(int n) { return QByteArray::number(n).rightJustified(10, ' '); }
    static QByteArray f20(double n)
    {
        const auto s = QByteArray::number(n, 'g', 12);
        require(std::isfinite(n) && s.size() <= 20, "输入数值超出求解范围");
        return s.rightJustified(20, ' ');
    }

    static void saveCard(const QDir &job, const QString &name, const QByteArray &bytes)
    {
        QFile out(job.filePath(name));
        require(out.open(QIODevice::WriteOnly) && out.write(bytes) == bytes.size() && out.flush(),
                "写入失败 " + name);
    }

    struct Model
    {
        QVector<double> x; // 21 个节点的位置
        double scale;      // 相对于基准钢梁的加载时间倍率
        double rho;        // 密度，g/mm³
        double nu;         // 泊松比
        int loadIndex;     // 载荷处的节点下标，从 0 开始
        bool twoLoads;     // 两堆在跨中重合时合并为一个载荷
    };

    static Model makeModel(const Beam::Input &in, const Beam::LoadCase &load)
    {
        const double L = in.L_mm, b = in.original.b_mm, h = in.original.h_mm;
        const double E = in.E_MPa, a = load.x_mm;
        auto positive = [](double v)
        { return std::isfinite(v) && v > 0.; };
        require(positive(L) && positive(b) && positive(h) && positive(E) &&
                    positive(load.P_N) && positive(in.limit_mm),
                "请检查尺寸、材料、载荷和挠度限值");
        require(a > 0. && a < L && (!load.symmetricPair || a <= L / 2.),
                "载荷应在两支座之间。双堆请填写左侧位置。");
        // 本课设按参数页的预设模量识别材料。未给密度和泊松比的自定义材料暂不计算。
        const bool aluminum = E == 68900.;
        require(aluminum || E == 200000. || E == 206000. || E == 210000.,
                "请选用参数页的预设材料。自定义材料还需提供密度和泊松比。");
        const double rho = aluminum ? 0.00270 : 0.00785; // g/mm³
        Model model;
        model.rho = rho;
        model.nu = aluminum ? 0.33 : 0.30;
        // 用简支梁一阶弯曲周期的比例缩放时间。实际运行后仍要检查振动和能量。
        model.scale = std::pow(L / 1200., 2) * (50. / h) * std::sqrt((rho / 0.00785) * (200000. / E));
        require(positive(model.scale), "加载时间无效");

        // 默认分成 20 段。把邻近节点移到载荷处，避免把用户的载荷吸附到错误位置。
        for (int j = 0; j < nodeCount; ++j)
            model.x.append(L * (double(j) / elementCount));
        model.twoLoads = load.symmetricPair && a < L / 2.;
        const int last = model.twoLoads ? elementCount / 2 - 1 : elementCount - 1;
        model.loadIndex = qBound(1, qRound(elementCount * (a / L)), last);
        model.x[model.loadIndex] = a;
        if (model.twoLoads)
            model.x[elementCount - model.loadIndex] = L - a;
        for (int j = 1; j < nodeCount; ++j)
            require(model.x[j] - model.x[j - 1] >= L / 2000.,
                    "载荷位置过于接近支座或跨中，当前网格需要细化");

        return model;
    }

    static void writeInputs(const Beam::Input &in, const Beam::LoadCase &load,
                            const Model &model, const QDir &job)
    {
        const double b = in.original.b_mm, h = in.original.h_mm;
        const int k = model.loadIndex;
        // 左端铰支，右端滚支。X 沿梁轴，Y 沿宽度，Z 沿高度。单位为 g、mm、ms、N。
        QByteArray s = "#RADIOSS STARTER\n/BEGIN\nbeam\n";
        s += i10(2022) + i10(0) + "\n";
        const QByteArray units = "                   g                  mm                  ms\n";
        s += units + units;
        s += "/MAT/ELAST/1\nElastic\n" + f20(model.rho) + "\n" + f20(in.E_MPa) + f20(model.nu) + "\n";
        const double u = qMin(b, h), v = qMax(b, h);
        const double J = v * u * u * u * (1. / 3. - 0.21 * (u / v) * (1. - std::pow(u / v, 4) / 12.));
        s += "/PROP/BEAM/1\nRect\n                    \n" + f20(0.) + f20(0.01) + "\n";
        s += f20(b * h) + f20(in.original.inertia()) + f20(h * b * b * b / 12.) + f20(J) + "\n";
        s += "   000 000         1\n/PART/1\nPrism\n" + i10(1) + i10(1) + i10(0) + "\n/NODE\n";
        for (int j = 0; j < nodeCount; ++j)
            s += i10(j + 1) + f20(model.x[j]) + f20(0) + f20(0) + "\n";
        s += "/BEAM/1\n";
        for (int j = 1; j < nodeCount; ++j)
            s += i10(j) + i10(j) + i10(j + 1) + i10(0) + f20(0) + f20(1) + f20(0) + "\n";
        s += "/GRNOD/NODE/1\nLeft\n" + i10(1) + "\n/GRNOD/NODE/2\nRight\n" + i10(nodeCount) + "\n";
        s += "/GRNOD/NODE/3\nLoad\n" + i10(k + 1);
        if (model.twoLoads)
            s += i10(nodeCount - k);
        s += "\n/BCS/1\nPin\n   111 100         0         1\n/BCS/2\nRoller\n   011 000         0         2\n";

        // 双堆均分总力。两堆恰好重合时只对跨中节点施加一次总力。
        const double force = load.P_N / (model.twoLoads ? 2. : 1.);
        // 基准梁平滑加载 300 ms，再保持 60 ms。读取结果时只取保载段。
        const double t = model.scale;
        s += "/FUNCT/1\nRamp\n";
        for (int j = 0; j <= 100; ++j)
            s += f20(3. * j * t) + f20(-force * (1. - std::cos(3.141592653589793 * j / 100.)) / 2.) + "\n";
        s += f20(360. * t) + f20(-force) + "\n/CLOAD/1\nVertical\n";
        s += i10(1) + "         Z" + i10(0) + i10(0) + i10(3) + "          " + f20(1) + f20(1) + "\n";
        s += "/TH/NODE/1\nSpan\n        DZ\n";
        for (int j = 1; j <= nodeCount; ++j)
            s += i10(j) + i10(0) + "N" + QByteArray::number(j).rightJustified(3, '0') + "\n";
        s += "/END\n";
        saveCard(job, "beam_0000.rad", s);
        QByteArray engine = "#RADIOSS ENGINE\n/RUN/beam/1\n" + f20(360. * t) + "\n/TFILE\n" + f20(0.5 * t) + "\n";
        // 读取节点位移只需要时程数据，不请求动画文件。
        engine += "/PRINT/1000\n";
        saveCard(job, "beam_0001.rad", engine);
    }

    static Result readResult(const QDir &job, double limit, const QVector<double> &x, double scale)
    {
        QFile file(job.filePath("beamT01.csv"));
        require(file.open(QIODevice::ReadOnly | QIODevice::Text), "读取 CSV 失败");
        // 输入文件只请求节点 DZ。按给每个节点设置的 N001 至 N021 标识找列，不假定列号。
        const auto header = file.readLine().trimmed().split(',');
        QVector<int> columns;
        for (int i = 1; i <= nodeCount; ++i)
        {
            const auto key = " N" + QByteArray::number(i).rightJustified(3, '0') + " ";
            int index = -1;
            for (int j = 0; j < header.size(); ++j)
                if (header[j].contains(key))
                    index = j;
            require(index > 0, "缺少竖向位移列");
            columns.append(index);
        }
        const int ie = header.indexOf("\"INTERNAL ENERGY\"");
        const int ke = header.indexOf("\"KINETIC ENERGY\"");
        const int rot = header.indexOf("\"ROTATION ENERGY\"");
        require(ie > 0 && ke > 0 && rot > 0 && header.first() == "\"time\"", "列头不匹配");
        Result r;
        r.limitMm = limit;
        r.nodeXMm = x;
        r.nodeDownMm.fill(0., nodeCount);
        QVector<double> low(nodeCount, 1e100), high(nodeCount, -1e100);
        int count = 0;
        double last = -1., energyRatio = 0.;
        while (!file.atEnd())
        {
            const auto row = file.readLine().trimmed().split(',');
            if (row.size() == 1 && row.first().isEmpty())
                continue;
            require(row.size() == header.size(), "CSV 不完整");
            auto get = [&](int col)
            {
                bool ok = false;
                const double v = row[col].toDouble(&ok);
                require(ok && std::isfinite(v), "无效数值");
                return v;
            };
            last = get(0);
            if (last < 300. * scale)
                continue;
            require(get(ie) > 0, "内能异常");
            energyRatio = qMax(energyRatio, (get(ke) + get(rot)) / get(ie));
            ++count;
            for (int j = 0; j < nodeCount; ++j)
            {
                const double w = -get(columns[j]);
                low[j] = qMin(low[j], w);
                high[j] = qMax(high[j], w);
                r.nodeDownMm[j] += w;
            }
        }
        // 基准保载段每 0.5 ms 采样一次，应约有 120 个采样点。
        require(count >= 115 && last >= 359. * scale, "未完成保载阶段");
        double spread = 0;
        for (int j = 0; j < nodeCount; ++j)
        {
            r.nodeDownMm[j] /= count;
            spread = qMax(spread, high[j] - low[j]);
            if (r.nodeDownMm[j] > r.peakMm)
            {
                r.peakMm = r.nodeDownMm[j];
                r.peakXMm = x[j];
            }
        }
        // 课设自检阈值。保载过程仍在明显振动时拒绝输出结论。
        require(r.peakMm > 0 && spread < 0.005 * r.peakMm && energyRatio < 0.001,
                "保载阶段仍有明显振动，不能当作静态结果");
        r.passes = r.peakMm <= limit;
        return r;
    }

    Result solveOne(const Beam::Input &in, const Beam::LoadCase &load, const QDir &root)
    {
        require(root.exists(), "找不到 OpenRadioss，请检查 " + root.absolutePath());

        // 每个工况独占一个临时目录。正常返回或抛出异常时由 Qt 清理。
        QTemporaryDir tempDir(QDir::temp().filePath("FastCAE-Beam-XXXXXX"));
        require(tempDir.isValid(), "无法创建求解临时目录，" + tempDir.errorString());
        const QDir job(tempDir.path());

        // 写入模型，运行预处理器和求解器，再把时程转换为临时 CSV。
        const Model model = makeModel(in, load);
        writeInputs(in, load, model, job);
        run(root, job, "starter_win64.exe", {"-i", "beam_0000.rad", "-nt", "1"}, "beam_0000_0001.rst");
        run(root, job, "engine_win64.exe", {"-i", "beam_0001.rad", "-nt", "1"}, "beamT01");
        run(root, job, "th_to_csv_win64.exe", {"beamT01"}, "beamT01.csv");

        // 返回值包含节点坐标和挠度，页面无需再访问临时文件。
        return readResult(job, in.limit_mm, model.x, model.scale);
    }
}
