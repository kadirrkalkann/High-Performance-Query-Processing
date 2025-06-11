#include "../../includes.hpp"
#include "result.hpp"
int main()
{
    UserBenchmarkParameters ubp;
    ubp.largestTable = "lineitem";
    auto lineitem0 = make_unique<VectorScan>("lineitem");
    IU* l_comment_27 = lineitem0->getIU("l_comment");
    IU* l_orderkey_12 = lineitem0->getIU("l_orderkey");
    IU* l_shipmode_26 = lineitem0->getIU("l_shipmode");
    IU* l_returnflag_20 = lineitem0->getIU("l_returnflag");
    IU* l_receiptdate_24 = lineitem0->getIU("l_receiptdate");
    IU* l_partkey_13 = lineitem0->getIU("l_partkey");
    IU* l_suppkey_14 = lineitem0->getIU("l_suppkey");
    IU* l_linenumber_15 = lineitem0->getIU("l_linenumber");
    IU* l_extendedprice_17 = lineitem0->getIU("l_extendedprice");
    IU* l_quantity_16 = lineitem0->getIU("l_quantity");
    IU* l_discount_18 = lineitem0->getIU("l_discount");
    IU* l_shipinstruct_25 = lineitem0->getIU("l_shipinstruct");
    IU* l_shipdate_22 = lineitem0->getIU("l_shipdate");
    IU* l_tax_19 = lineitem0->getIU("l_tax");
    IU* l_linestatus_21 = lineitem0->getIU("l_linestatus");
    IU* l_commitdate_23 = lineitem0->getIU("l_commitdate");
    auto expr3 = makeCallExp("std::less()", make_unique<IUExp>(l_commitdate_23), make_unique<IUExp>(l_receiptdate_24));
    auto map3 = make_unique<Map>(std::move(lineitem0), std::move(expr3), "computedIU0", Type::Bool);
    IU* computedIU0 = map3->getIU("computedIU0");
    auto selIu0 = make_unique<IUExp>(computedIU0);
    auto sel5 = make_unique<Selection>(std::move(map3), make_unique<IUExp>(computedIU0));
    auto orders1 = make_unique<VectorScan>("orders");
    IU* o_comment_8 = orders1->getIU("o_comment");
    IU* o_shippriority_7 = orders1->getIU("o_shippriority");
    IU* o_clerk_6 = orders1->getIU("o_clerk");
    IU* o_orderpriority_5 = orders1->getIU("o_orderpriority");
    IU* o_totalprice_3 = orders1->getIU("o_totalprice");
    IU* o_orderstatus_2 = orders1->getIU("o_orderstatus");
    IU* o_orderdate_4 = orders1->getIU("o_orderdate");
    IU* o_custkey_1 = orders1->getIU("o_custkey");
    IU* o_orderkey_0 = orders1->getIU("o_orderkey");
    auto expr4 = makeCallExp("std::greater_equal()", make_unique<IUExp>(o_orderdate_4), make_unique<ConstExp<int32_t>>(2449170));
    auto map4 = make_unique<Map>(std::move(orders1), std::move(expr4), "computedIU1", Type::Bool);
    IU* computedIU1 = map4->getIU("computedIU1");
    auto selIu1 = make_unique<IUExp>(computedIU1);
    auto sel6 = make_unique<Selection>(std::move(map4), make_unique<IUExp>(computedIU1));
    auto expr5 = makeCallExp("std::less_equal()", make_unique<IUExp>(o_orderdate_4), make_unique<ConstExp<int32_t>>(2449261));
    auto map5 = make_unique<Map>(std::move(sel6), std::move(expr5), "computedIU2", Type::Bool);
    IU* computedIU2 = map5->getIU("computedIU2");
    auto selIu2 = make_unique<IUExp>(computedIU2);
    auto sel7 = make_unique<Selection>(std::move(map5), make_unique<IUExp>(computedIU2));
    auto join2 = make_unique<LeftSemiJoin>(std::move(sel7), std::move(sel5), std::vector<IU*> { o_orderkey_0 }, std::vector<IU*> { l_orderkey_12 }, nullptr);
    IU* o_orderpriority_32 = o_orderpriority_5;
    auto gb3 = make_unique<GroupBy>(std::move(join2), IUSet({ o_orderpriority_32 }));
    gb3->addAggregate(make_unique<CountAggregate>("countstar____33"));
    IU* countstar____33 = gb3->getIU("countstar____33");
    auto sort4 = make_unique<Sort>(std::move(gb3), vector<IU*> { o_orderpriority_32 }, std::vector<bool> { false });
    IU* o_orderpriority = o_orderpriority_32;
    IU* order_count = countstar____33;
    produce(std::move(sort4), std::vector<IU*> { o_orderpriority, order_count }, std::vector<std::string> { "o_orderpriority", "order_count" }, make_unique<AssertTupleSink>(expectedValues), ubp);
    return 0;
}
