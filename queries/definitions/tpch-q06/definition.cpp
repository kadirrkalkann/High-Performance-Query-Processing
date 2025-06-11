#include "../../includes.hpp"
#include "result.hpp"
int main()
{
    UserBenchmarkParameters ubp;
    ubp.largestTable = "lineitem";
    auto lineitem0 = make_unique<VectorScan>("lineitem");
    IU* l_comment_15 = lineitem0->getIU("l_comment");
    IU* l_shipmode_14 = lineitem0->getIU("l_shipmode");
    IU* l_orderkey_0 = lineitem0->getIU("l_orderkey");
    IU* l_partkey_1 = lineitem0->getIU("l_partkey");
    IU* l_linestatus_9 = lineitem0->getIU("l_linestatus");
    IU* l_suppkey_2 = lineitem0->getIU("l_suppkey");
    IU* l_discount_6 = lineitem0->getIU("l_discount");
    IU* l_linenumber_3 = lineitem0->getIU("l_linenumber");
    IU* l_shipdate_10 = lineitem0->getIU("l_shipdate");
    IU* l_extendedprice_5 = lineitem0->getIU("l_extendedprice");
    IU* l_shipinstruct_13 = lineitem0->getIU("l_shipinstruct");
    IU* l_tax_7 = lineitem0->getIU("l_tax");
    IU* l_returnflag_8 = lineitem0->getIU("l_returnflag");
    IU* l_commitdate_11 = lineitem0->getIU("l_commitdate");
    IU* l_quantity_4 = lineitem0->getIU("l_quantity");
    IU* l_receiptdate_12 = lineitem0->getIU("l_receiptdate");
    auto expr5 = makeCallExp("std::greater_equal()", make_unique<IUExp>(l_shipdate_10), make_unique<ConstExp<int32_t>>(2449354));
    auto map5 = make_unique<Map>(std::move(lineitem0), std::move(expr5), "computedIU0", Type::Bool);
    IU* computedIU0 = map5->getIU("computedIU0");
    auto selIu0 = make_unique<IUExp>(computedIU0);
    auto sel2 = make_unique<Selection>(std::move(map5), make_unique<IUExp>(computedIU0));
    auto expr6 = makeCallExp("std::less_equal()", make_unique<IUExp>(l_shipdate_10), make_unique<ConstExp<int32_t>>(2449718));
    auto map6 = make_unique<Map>(std::move(sel2), std::move(expr6), "computedIU1", Type::Bool);
    IU* computedIU1 = map6->getIU("computedIU1");
    auto selIu1 = make_unique<IUExp>(computedIU1);
    auto sel3 = make_unique<Selection>(std::move(map6), make_unique<IUExp>(computedIU1));
    auto expr7 = makeCallExp("std::greater_equal()", make_unique<IUExp>(l_discount_6), make_unique<ConstExp<double>>(0.050000));
    auto map7 = make_unique<Map>(std::move(sel3), std::move(expr7), "computedIU2", Type::Bool);
    IU* computedIU2 = map7->getIU("computedIU2");
    auto selIu2 = make_unique<IUExp>(computedIU2);
    auto sel4 = make_unique<Selection>(std::move(map7), make_unique<IUExp>(computedIU2));
    auto expr8 = makeCallExp("std::less_equal()", make_unique<IUExp>(l_discount_6), make_unique<ConstExp<double>>(0.070000));
    auto map8 = make_unique<Map>(std::move(sel4), std::move(expr8), "computedIU3", Type::Bool);
    IU* computedIU3 = map8->getIU("computedIU3");
    auto selIu3 = make_unique<IUExp>(computedIU3);
    auto sel5 = make_unique<Selection>(std::move(map8), make_unique<IUExp>(computedIU3));
    auto expr9 = makeCallExp("std::less_equal()", make_unique<IUExp>(l_quantity_4), make_unique<ConstExp<double>>(23.990000));
    auto map9 = make_unique<Map>(std::move(sel5), std::move(expr9), "computedIU4", Type::Bool);
    IU* computedIU4 = map9->getIU("computedIU4");
    auto selIu4 = make_unique<IUExp>(computedIU4);
    auto sel6 = make_unique<Selection>(std::move(map9), make_unique<IUExp>(computedIU4));
    auto expr10 = makeCallExp("std::multiplies()", make_unique<IUExp>(l_extendedprice_5), make_unique<IUExp>(l_discount_6));
    auto map10 = make_unique<Map>(std::move(sel6), std::move(expr10), "sum___19input", Type::Double);
    IU* sum___19input = map10->getIU("sum___19input");
    auto gb1 = make_unique<GroupBy>(std::move(map10), IUSet());
    gb1->addAggregate(make_unique<SumAggregate>("sum___19", sum___19input));
    IU* sum___19 = gb1->getIU("sum___19");
    IU* revenue = sum___19;
    produce(std::move(gb1), std::vector<IU*> { revenue }, std::vector<std::string> { "revenue" }, make_unique<AssertTupleSink>(expectedValues), ubp);
    return 0;
}
