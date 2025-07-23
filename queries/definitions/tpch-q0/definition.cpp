#include "../../includes.hpp"
#include "result.hpp"
int main()
{
    UserBenchmarkParameters ubp;
    ubp.largestTable = "lineitem";
    // VectorScan usage count per table
    static const std::unordered_map<std::string, int> vectorScanCounts = {
        { "lineitem", 3 }
    };

    // Table scan summary:
    // - Table 'lineitem' will be scanned 3 times

    auto lineitem0 = make_unique<VectorScan>("lineitem", &vectorScanCounts);
    IU* l_comment_34 = lineitem0->getIU("l_comment");
    IU* l_shipmode_33 = lineitem0->getIU("l_shipmode");
    IU* l_shipinstruct_32 = lineitem0->getIU("l_shipinstruct");
    IU* l_orderkey_19 = lineitem0->getIU("l_orderkey");
    IU* l_partkey_20 = lineitem0->getIU("l_partkey");
    IU* l_quantity_23 = lineitem0->getIU("l_quantity");
    IU* l_tax_26 = lineitem0->getIU("l_tax");
    IU* l_commitdate_30 = lineitem0->getIU("l_commitdate");
    IU* l_suppkey_21 = lineitem0->getIU("l_suppkey");
    IU* l_receiptdate_31 = lineitem0->getIU("l_receiptdate");
    IU* l_returnflag_27 = lineitem0->getIU("l_returnflag");
    IU* l_discount_25 = lineitem0->getIU("l_discount");
    IU* l_linenumber_22 = lineitem0->getIU("l_linenumber");
    IU* l_linestatus_28 = lineitem0->getIU("l_linestatus");
    IU* l_extendedprice_24 = lineitem0->getIU("l_extendedprice");
    IU* l_shipdate_29 = lineitem0->getIU("l_shipdate");
    auto lineitem1 = make_unique<VectorScan>("lineitem", &vectorScanCounts);
    IU* l_comment_15 = lineitem1->getIU("l_comment");
    IU* l_shipmode_14 = lineitem1->getIU("l_shipmode");
    IU* l_orderkey_0 = lineitem1->getIU("l_orderkey");
    IU* l_partkey_1 = lineitem1->getIU("l_partkey");
    IU* l_linestatus_9 = lineitem1->getIU("l_linestatus");
    IU* l_suppkey_2 = lineitem1->getIU("l_suppkey");
    IU* l_discount_6 = lineitem1->getIU("l_discount");
    IU* l_linenumber_3 = lineitem1->getIU("l_linenumber");
    IU* l_shipdate_10 = lineitem1->getIU("l_shipdate");
    IU* l_extendedprice_5 = lineitem1->getIU("l_extendedprice");
    IU* l_shipinstruct_13 = lineitem1->getIU("l_shipinstruct");
    IU* l_tax_7 = lineitem1->getIU("l_tax");
    IU* l_returnflag_8 = lineitem1->getIU("l_returnflag");
    IU* l_commitdate_11 = lineitem1->getIU("l_commitdate");
    IU* l_quantity_4 = lineitem1->getIU("l_quantity");
    IU* l_receiptdate_12 = lineitem1->getIU("l_receiptdate");
    auto lineitem2 = make_unique<VectorScan>("lineitem", &vectorScanCounts);
    IU* l_shipmode_54 = lineitem2->getIU("l_shipmode");
    IU* l_shipinstruct_53 = lineitem2->getIU("l_shipinstruct");
    IU* l_orderkey_40 = lineitem2->getIU("l_orderkey");
    IU* l_quantity_44 = lineitem2->getIU("l_quantity");
    IU* l_linestatus_49 = lineitem2->getIU("l_linestatus");
    IU* l_partkey_41 = lineitem2->getIU("l_partkey");
    IU* l_linenumber_43 = lineitem2->getIU("l_linenumber");
    IU* l_discount_46 = lineitem2->getIU("l_discount");
    IU* l_returnflag_48 = lineitem2->getIU("l_returnflag");
    IU* l_shipdate_50 = lineitem2->getIU("l_shipdate");
    IU* l_commitdate_51 = lineitem2->getIU("l_commitdate");
    IU* l_comment_55 = lineitem2->getIU("l_comment");
    IU* l_suppkey_42 = lineitem2->getIU("l_suppkey");
    IU* l_extendedprice_45 = lineitem2->getIU("l_extendedprice");
    IU* l_tax_47 = lineitem2->getIU("l_tax");
    IU* l_receiptdate_52 = lineitem2->getIU("l_receiptdate");
    lineitem2->addPredicate(make_unique<TablePredicateExp>(pred::Kind::GreaterThan, TablePredicateOperand::column(l_receiptdate_52), TablePredicateOperand::column(l_commitdate_51)));
    auto join3 = make_unique<RightAntiJoin>(std::move(lineitem2), std::move(lineitem1), std::vector<IU*> { l_orderkey_40 }, std::vector<IU*> { l_orderkey_0 }, makeCallExp("std::not_equal_to()", make_unique<IUExp>(l_suppkey_42), make_unique<IUExp>(l_suppkey_2)));
    auto join4 = make_unique<LeftSemiJoin>(std::move(join3), std::move(lineitem0), std::vector<IU*> { l_orderkey_0 }, std::vector<IU*> { l_orderkey_19 }, makeCallExp("std::not_equal_to()", make_unique<IUExp>(l_suppkey_21), make_unique<IUExp>(l_suppkey_2)));
    IU* l_orderkey = l_orderkey_0;
    IU* l_suppkey = l_suppkey_2;
    produce(std::move(join4), std::vector<IU*> { l_orderkey, l_suppkey }, std::vector<std::string> { "l_orderkey", "l_suppkey" }, make_unique<AssertTupleSink>(expectedValues), ubp);
    return 0;
}
